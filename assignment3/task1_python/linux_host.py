"""
linux_host.py
LinuxHost subclass that retrieves hardware info using Linux system commands and
the cross-platform psutil library as a reliable fallback.
"""

import re
import shutil
import socket
import subprocess

from host_info import HostInfo


class LinuxHost(HostInfo):
    """
    Retrieves hardware information on a Linux system.
    Primary strategy: parse output of standard Linux CLI tools.
    Fallback strategy: use psutil for portability inside containers/VMs.
    """

    def get_hardware_info(self):
        self.hostname = self._get_hostname()
        self.ip = self._get_ip()
        self.cpu = self._get_cpu()
        self.memory = self._get_memory()
        self.disk_size = self._get_disk()

    # ------------------------------------------------------------------
    # Private helpers
    # ------------------------------------------------------------------

    def _get_hostname(self):
        return socket.gethostname()

    def _get_ip(self):
        try:
            # Connect to an external address to discover the outbound interface IP
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
                sock.connect(("8.8.8.8", 80))
                return sock.getsockname()[0]
        except OSError:
            return socket.gethostbyname(socket.gethostname())

    def _get_cpu(self):
        # Try reading from /proc/cpuinfo first (available on all Linux systems)
        try:
            with open("/proc/cpuinfo", "r") as f:
                for line in f:
                    if line.startswith("model name"):
                        return line.split(":", 1)[1].strip()
        except OSError:
            pass

        # Fallback: lscpu
        try:
            output = subprocess.check_output(
                ["lscpu"], text=True, stderr=subprocess.DEVNULL
            )
            for line in output.splitlines():
                if "Model name" in line:
                    return line.split(":", 1)[1].strip()
        except (subprocess.SubprocessError, FileNotFoundError):
            pass

        # Last resort: psutil
        try:
            import psutil  # type: ignore

            freq = psutil.cpu_freq()
            cores = psutil.cpu_count(logical=True)
            if freq:
                return f"{cores} core(s) @ {freq.current:.0f} MHz"
            return f"{cores} core(s)"
        except Exception:
            return "Unknown"

    def _get_memory(self):
        # /proc/meminfo is always present on Linux
        try:
            with open("/proc/meminfo", "r") as f:
                for line in f:
                    if line.startswith("MemTotal"):
                        kb = int(line.split()[1])
                        gb = round(kb / (1024 ** 2), 2)
                        return f"{gb} GB"
        except OSError:
            pass

        # Fallback: free -m
        try:
            output = subprocess.check_output(
                ["free", "-m"], text=True, stderr=subprocess.DEVNULL
            )
            for line in output.splitlines():
                if line.lower().startswith("mem"):
                    total_mb = int(line.split()[1])
                    return f"{round(total_mb / 1024, 2)} GB"
        except (subprocess.SubprocessError, FileNotFoundError):
            pass

        # Last resort: psutil
        try:
            import psutil  # type: ignore

            total = psutil.virtual_memory().total
            return f"{round(total / (1024 ** 3), 2)} GB"
        except Exception:
            return "Unknown"

    def _get_disk(self):
        # df is universally available on Linux
        try:
            output = subprocess.check_output(
                ["df", "-BG", "/"], text=True, stderr=subprocess.DEVNULL
            )
            lines = output.strip().splitlines()
            if len(lines) >= 2:
                total_g = lines[1].split()[1]  # e.g. "50G"
                return total_g
        except (subprocess.SubprocessError, FileNotFoundError):
            pass

        # Fallback: shutil.disk_usage (pure Python)
        try:
            usage = shutil.disk_usage("/")
            gb = round(usage.total / (1024 ** 3), 2)
            return f"{gb} GB"
        except Exception:
            return "Unknown"
