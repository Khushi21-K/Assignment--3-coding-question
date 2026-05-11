"""
main.py
Entry point for the hardware info utility.
Detects the current operating system and instantiates the appropriate
platform-specific host class to fetch and display system information.
"""

import platform
import sys


def main():
    os_name = platform.system()

    if os_name == "Linux":
        from linux_host import LinuxHost
        host = LinuxHost()
    elif os_name == "Windows":
        from windows_host import WindowsHost
        host = WindowsHost()
    else:
        print(f"Unsupported operating system: {os_name}")
        sys.exit(1)

    print(f"Detected OS: {os_name}")
    print("Fetching hardware information...\n")

    host.get_hardware_info()
    host.display_hardware_info()


if __name__ == "__main__":
    main()
