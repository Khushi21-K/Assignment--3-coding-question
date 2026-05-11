"""
windows_host.py
WindowsHost subclass that retrieves hardware info using Windows Management
Instrumentation (WMI via subprocess) and the winreg / wmi modules.
"""

import re
import shutil
import socket
import subprocess

from host_info import HostInfo


class WindowsHost(HostInfo):
    """
    Retrieves hardware information on a Windows system.
    Uses WMIC (available on all modern Windows versions) as the primary
    strategy, with psutil as a portable fallback.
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
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
                sock.connect(("8.8.8.8", 80))
                return sock.getsockname()[0]
        except OSError:
            return socket.gethostbyname(socket.gethostname())

    def _run_wmic(self, *args):
        """Run a WMIC command and return stdout, or None on failure."""
        try:
            result = subprocess.check_output(
                ["wmic"] + list(args),
                text=True,
                stderr=subprocess.DEVNULL,
                creationflags=subprocess.CREATE_NO_WINDOW if hasattr(subprocess, "CREATE_NO_WINDOW") else 0,
            )
            return result.strip()
        except (subprocess.SubprocessError, FileNotFoundError):
            return None

    def _get_cpu(self):
        output = self._run_wmic("cpu", "get", "Name", "/value")
        if output:
            for line in output.splitlines():
                if "Name=" in line:
                    return line.split("=", 1)[1].strip()

        # Fallback: psutil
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
        output = self._run_wmic("ComputerSystem", "get", "TotalPhysicalMemory", "/value")
        if output:
            for line in output.splitlines():
                if "TotalPhysicalMemory=" in line:
                    bytes_val = int(line.split("=", 1)[1].strip())
                    return f"{round(bytes_val / (1024 ** 3), 2)} GB"

        # Fallback: psutil
        try:
            import psutil  # type: ignore

            total = psutil.virtual_memory().total
            return f"{round(total / (1024 ** 3), 2)} GB"
        except Exception:
            return "Unknown"

    def _get_disk(self):
        output = self._run_wmic("DiskDrive", "get", "Size", "/value")
        if output:
            sizes = [
                int(line.split("=", 1)[1].strip())
                for line in output.splitlines()
                if line.startswith("Size=") and line.split("=", 1)[1].strip().isdigit()
            ]
            if sizes:
                total_gb = round(sum(sizes) / (1024 ** 3), 2)
                return f"{total_gb} GB"

        # Fallback: shutil.disk_usage on C drive
        try:
            usage = shutil.disk_usage("C:\\")
            return f"{round(usage.total / (1024 ** 3), 2)} GB"
        except Exception:
            return "Unknown"
