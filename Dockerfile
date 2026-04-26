FROM mcr.microsoft.com/windows/servercore:ltsc2022

# 1. Install OpenSSH
RUN powershell -Command Add-WindowsCapability -Online -Name OpenSSH.Server~~~~0.0.1.0; Set-Service -Name sshd -StartupType 'Automatic'

# 2. Force PowerShell as the Default Shell for SSH (This fixes your issue)
RUN powershell -Command New-ItemProperty -Path "HKLM:\SOFTWARE\OpenSSH" -Name "DefaultShell" -Value "C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe" -PropertyType String -Force

# 3. Create Bait User and Logging Directory
RUN net user GuestUser TrapPassword123 /add /y
RUN mkdir C:\Logs

# 4. Enable PowerShell Transcription
RUN powershell -Command "New-Item -Path 'HKLM:\Software\Policies\Microsoft\Windows\PowerShell\Transcription' -Force; Set-ItemProperty -Path 'HKLM:\Software\Policies\Microsoft\Windows\PowerShell\Transcription' -Name 'EnableTranscripting' -Value 1; Set-ItemProperty -Path 'HKLM:\Software\Policies\Microsoft\Windows\PowerShell\Transcription' -Name 'OutputDirectory' -Value 'C:\Logs'; Set-ItemProperty -Path 'HKLM:\Software\Policies\Microsoft\Windows\PowerShell\Transcription' -Name 'IncludeInvocationHeader' -Value 1"

EXPOSE 22

CMD ["powershell", "Start-Service sshd; while($true) { Get-Service sshd; Start-Sleep -Seconds 60 }"]