#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <thread>
#include <map>
#include <vector>
#include <fstream>
#include <ctime>

#pragma comment(lib, "ws2_32.lib")

// --- 1. CONFIGURATION ---
const int LISTEN_PORT = 4444;      // The port your C++ tool actually sits on
const int DOCKER_SSH_PORT = 2222;  // The "secret" port where Docker is waiting with the SSH container
const std::string LOCALHOST = "127.0.0.1";
// A simple map of common ports to their typical banners
std::map<int, std::string> signatures = {
    {21, "220 (vsFTPd 3.0.3)\r\n"},
	{22, "SSH-2.0-OpenSSH_8.2p1 Ubuntu-4ubuntu0.1\r\n"},
	{25, "220 ://google.com ESMTP q123si4567890pld.123 - gsmtp\r\n" },
	{53, ";; ->>HEADER<<- opcode: QUERY, status: NOERROR, id: 12345\r\n"},
    {80, "HTTP/1.1 200 OK\r\nServer: Apache/2.4.41 (Ubuntu)\r\n\r\n"},
	{110, "+OK POP3 server ready\r\n"},
    {143, "* OK [CAPABILITY IMAP4rev1 LITERAL+ SASL-IR LOGIN-REFERRALS ID ENABLE IDLE STARTTLS AUTH=PLAIN] Dovecot ready.\r\n" },
    {443, "HTTP/1.1 403 Forbidden\r\nServer: nginx/1.18.0\r\nConnection: close\r\n\r\n"},
    {3306, "5.7.24-0ubuntu0.18.04.1-log MySQL Community Server (GPL)\r\n"},
    {3389, "\x03\x00\x00\x13\x0e\xe0\x00\x00\x00\x00\x00\x01\x00\x08\x00\x03\x00\x00\x00\r\n"},
    {5432, "EF3G hostssl all all 0.0.0.0/0 md5"}
};

// --- 2. DATA BRIDGE (THE "DUMP" LOGIC) ---
// This moves data between the Intruder and the Docker Container
void bridge(SOCKET from, SOCKET to) {
    char buf[4096];
    int bytes;
    while ((bytes = recv(from, buf, sizeof(buf), 0)) > 0) {
        send(to, buf, bytes, 0);
    }
    closesocket(from);
    closesocket(to);
}
// -- - 3. CONNECTION HANDLER-- -
void handle_client(SOCKET client_socket) {
    // --- 1. CAPTURE INTRUDER IP ADDRESS ---
    sockaddr_in client_addr;
    int client_addr_len = sizeof(client_addr);
    getpeername(client_socket, (sockaddr*)&client_addr, &client_addr_len);

    char ip_str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr.sin_addr, ip_str, INET_ADDRSTRLEN);

    // --- 2. IDENTIFY THE TARGET PORT ---
    sockaddr_in addr;
    int addr_len = sizeof(addr);
    getsockname(client_socket, (sockaddr*)&addr, &addr_len);
    int target_port = ntohs(addr.sin_port);

    // --- 3. GET CURRENT TIMESTAMP ---
    time_t now = time(0);
    char dt[26];
    ctime_s(dt, sizeof(dt), &now);
    std::string timestamp(dt);
    if (!timestamp.empty()) timestamp.pop_back(); // Remove newline

    // --- 4. LOG TO HONEYPOT FOLDER ---
    std::cout << "[ALERT] Connection from IP: " << ip_str << " on Port: " << target_port << std::endl;

    std::ofstream logfile;
    logfile.open("C:\\HoneypotLogs\\IntruderList.txt", std::ios_base::app);
    if (logfile.is_open()) {
        logfile << "[" << timestamp << "] IP: " << ip_str << " | Port: " << target_port << std::endl;
        logfile.close();
    }

    // --- 5. LOGIC BRANCHES ---

    // A. THE WEB TRAP (Port 80 or 443) for "website login" information collecting
    if (target_port == 80 || target_port == 443) {
        std::cout << "[!!!] WEB PROBE DETECTED. Serving Login Trap..." << std::endl;

        std::string html_payload =
            "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nConnection: keep-alive\r\n\r\n"
            "<html><head><title>Admin Portal</title></head><body style='font-family:sans-serif; text-align:center;'>"
            "<h2>Restricted Admin Access</h2>"
            "<form method='POST'>Username: <br><input type='text' name='user'><br>"
            "Password: <br><input type='password' name='pass'><br><br>"
            "<input type='submit' value='Login'></form></body></html>";

        send(client_socket, html_payload.c_str(), (int)html_payload.length(), 0);

        char buffer[2048] = { 0 }; // Increased buffer size
        int bytes_received = recv(client_socket, buffer, sizeof(buffer), 0);

        if (bytes_received > 0) {
            std::string request(buffer);

            if (request.find("user=") != std::string::npos) {
                // Get just the part with credentials to keep the log clean
                std::string creds = request.substr(request.find("user="));

                std::cout << "[>>>] CREDENTIALS STOLEN: " << creds << std::endl;

                // FORCE WRITE TO LOG FILE
                std::ofstream logfile;
                logfile.open("C:\\HoneypotLogs\\IntruderList.txt", std::ios_base::app);
                if (logfile.is_open()) {
                    logfile << "------------------------------------------" << std::endl;
                    logfile << "[" << timestamp << "] !!! WEB LOGIN ATTEMPTED !!!" << std::endl;
                    logfile << "RAW DATA: " << creds << std::endl;
                    logfile << "------------------------------------------" << std::endl;
                    logfile.flush(); // Force the data onto the hard drive
                    logfile.close(); // Close it immediately
                }

                // Send "Invalid Login" so they think it's a real site
                std::string error_msg = "<p style='color:red;'>Invalid login. Account flagged.</p>";
                send(client_socket, error_msg.c_str(), (int)error_msg.length(), 0);
            }
        }
        closesocket(client_socket);
    }

    // B. THE SSH TRAP (Port 22 or 4444)
    else if (target_port == 22 || target_port == 4444) {
        std::cout << "[>>>] SSH ATTEMPT! Bridging to Docker Container..." << std::endl;

        SOCKET container_sock = socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in container_addr = { AF_INET, htons(DOCKER_SSH_PORT) };
        inet_pton(AF_INET, LOCALHOST.c_str(), &container_addr.sin_addr);

        if (connect(container_sock, (sockaddr*)&container_addr, sizeof(container_addr)) != SOCKET_ERROR) {
            std::thread(bridge, client_socket, container_sock).detach();
            std::thread(bridge, container_sock, client_socket).detach();
        }
        else {
            closesocket(client_socket);
        }
    }

    // C. THE GENERAL SPOOF (Everything else)
    else {
        std::string response = signatures.count(target_port) ? signatures[target_port] : "220 Service Ready\r\n";
        send(client_socket, response.c_str(), (int)response.length(), 0);
        closesocket(client_socket);
    }
}


// --- 4. MAIN LOOP ---
// --- HELPER FUNCTION ---
void start_listener(int port) {
    SOCKET server_sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in server_addr = { AF_INET, htons(port), INADDR_ANY };

    if (bind(server_sock, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "[-] Failed to bind port " << port << ". It might be in use." << std::endl;
        return;
    }

    listen(server_sock, SOMAXCONN);
    std::cout << "[+] Listening for intruders on port: " << port << std::endl;

    while (true) {
        SOCKET client = accept(server_sock, NULL, NULL);
        if (client != INVALID_SOCKET) {
            // Each connection gets its own thread using the existing handle_client logic
            std::thread(handle_client, client).detach();
        }
    }
}

// --- MAIN FUNCTION ---
int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;

    std::cout << "==========================================" << std::endl;
    std::cout << "     ADVANCED INTRUDER TRAP ACTIVE" << std::endl;
    std::cout << "==========================================" << std::endl;

    // 1. Create a thread for every port in your signatures map
    for (auto const& [port, banner] : signatures) {
        std::thread(start_listener, port).detach();
    }

    // 2. Also start your "Secret" 4444 listener for the netsh catch-all
    std::thread(start_listener, 4444).detach();

    std::cout << "[!] All bait ports initialized. System ready." << std::endl;

    // Keep the main thread alive forever
    while (true) {
        Sleep(10000);
    }

    WSACleanup();
    return 0;
}
