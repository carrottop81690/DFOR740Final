
#  Advanced Intruder Trap (Honeypot)

## Project Overview
This tool is a multi-port honeypot designed to detect and log unauthorized network activity. It serves fake service banners for common ports (FTP, MySQL, etc.), hosts a deceptive web login trap for credential harvesting, and transparently bridges SSH attempts into a sandboxed Docker container for deep behavioral analysis. This was built with the help of Gemini (Google AI).

## Educational Disclaimer
This project was developed strictly for **educational purposes** as part of an academic assignment. It serves as a practical exploration of creating a defensive Windows tool for port scanning, and further defensive measures for an attacker trying to SSH into the system as well as trying to login to an “internal website” and collecting information from the attempts.

###  Build Requirements
*   **Compiler**: Visual Studio 2017, 2019, or 2022.
*   **Workload**: `Desktop development with C++` (includes MSVC and Windows SDK).
*   **Architecture**: Optimized for `x64` (64-bit).
*   **Dependencies**: The tool uses `winsock2.h`; the required library (`ws2_32.lib`) is linked automatically via code directives.

##  Quick Start (Windows Container Deployment)
1. **Switch to Windows Containers**: Ensure Docker Desktop is in Windows Container mode.
2. **Setup Host**: Run the `Windows Environment Setup` commands.
3. **Deploy Sandbox**: Build and run the container using the commands in Docker the section below.
4. **Compile & Run**: Build the solution in Visual Studio (`Release | x64`) and run the `.exe` as **Administrator**.


##  How It Works
1.  **Multi-Port Listening**: The tool spawns independent threads to listen on all ports defined in the `signatures` map.
2.  **Web Trap (80/443)**: Serves a fake "Admin Portal." If an intruder submits credentials, they are captured and logged to `C:\HoneypotLogs\IntruderList.txt`.
3.  **SSH Bridge (22/4444)**: When a connection hits the SSH port, the tool acts as a TCP proxy, bridging the connection to a "secret" Docker container running on port `2222`.
4.  **Signature Spoofing**: For other ports (like 3306 or 21), it sends authentic-looking banners to fool automated scanners.

## Windows Environment Setup

To allow the tool to capture traffic on restricted ports or redirect traffic, you must run these commands in an **Elevated PowerShell** prompt.

### 1. Port Forwarding (`netsh`)
Since some system ports might be protected or you may want to redirect all "catch-all" traffic to your tool’s management port (`4444`), use the following:

```powershell
# Redirect incoming traffic from port 22 to the tool's SSH handler
netsh interface portproxy add v4tov4 listenport=22 listenaddress=0.0.0.0 connectport=4444 connectaddress=127.0.0.1

# View all active port redirections
netsh interface portproxy show all
```

### 2. Firewall Exceptions
You must open the "bait" ports in the Windows Firewall to allow the tool to see the intruders:

```powershell
# Open common ports used by the signatures map
New-NetFirewallRule -DisplayName "Honeypot Bait" -Direction Inbound -Action Allow -Protocol TCP -LocalPort 21,22,25,53,80,110,143,443,3306,3389,4444
```

### 3. Log Directory Setup
The tool expects a specific directory to write logs. Create it and set permissions:

```powershell
New-Item -Path "C:\" -Name "HoneypotLogs" -ItemType "directory" -Force
# Ensure the tool has write access
icacls "C:\HoneypotLogs" /grant Everyone:(OI)(CI)M
```

##  Docker Integration
The backend uses a `mcr.microsoft.com/windows/servercore:ltsc2022`. The container is configured to:
*   Install **OpenSSH Server**.
*   Force **PowerShell** as the default SSH shell.
*   Create a bait user (`GuestUser`) for intruders to "find."
*   Enable **PowerShell Transcription** to log every command the intruder runs inside the sandbox.
*   The DockerFile is included to set up your container

### Build and Run the Sandbox:
```powershell
# 1. Build the image from the included Dockerfile
docker build -t win-ssh-trap .

# 2. Run the container
docker run -d --name ssh-sandbox -p 2222:22 win-ssh-trap
```
## Forensic Monitoring
All activity is centralized in **`C:\HoneypotLogs`** on your host machine for easy review.

#### 1. Intruder Metadata (`IntruderList.txt`)
This file contains the data captured by the C++ tool. It provides high-level visibility into who is hitting the trap.
*   **Connection Alerts**: Timestamps, Source IPs, and target ports.
*   **Web Trap Data**: Raw POST data containing usernames and passwords harvested from the fake "Admin Portal."

To watch this log update in real-time, run:
```powershell
Get-Content -Path "C:\HoneypotLogs\IntruderList.txt" -Wait
```

#### 2. Command Transcripts (`PowerShell_transcript.*.txt`)
Because the Docker sandbox is configured with **PowerShell Transcription** via the Registry, every keystroke an intruder enters is recorded. 
*   **Verbatim History**: See exactly what commands were run (e.g., `whoami`, `net user`, or malicious script downloads).
*   **Automatic Sync**: These files are saved directly to the host's log folder thanks to the Docker volume mapping.
*   **Forensic Timeline**: Each transcript includes an invocation header showing the exact start/end times and user metadata.

##  Download Compiled Binary
For users who do not wish to compile the source code, the latest stable executable is available here:

**[Download BWFinal.exe (v1.0.0)](https://github.com/carrottop81690/DFOR740Final/releases/download/v1.0.0/BWFinal.exe)**


## Security Warning
This tool is intended for **research and educational purposes only**. Deploying a honeypot on a production network can increase your attack surface. Ensure the Docker container is properly isolated and the host machine is hardened.

## License
This project is released under the **Unlicense**. You are free to copy, modify, publish, use, compile, sell, or distribute this software for any purpose. For more information, please refer to <http://unlicense.org>

## Contact
**Brett Wright**  
**Email:** carrottop81690@gmail.com  
**https://github.com/carrottop81690**

