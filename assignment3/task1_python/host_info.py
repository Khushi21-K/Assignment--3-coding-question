"""
host_info.py
Base abstract class for retrieving system hardware information.
"""

import json
import socket
from abc import ABC, abstractmethod


class HostInfo(ABC):
    """
    Abstract base class representing a host machine.
    Defines common attributes and enforces implementation of
    get_hardware_info() in platform-specific subclasses.
    """

    def __init__(self):
        self.hostname = None
        self.memory = None
        self.cpu = None
        self.ip = None
        self.disk_size = None

    @abstractmethod
    def get_hardware_info(self):
        """
        Query OS-level commands or APIs to populate hardware attributes.
        Must be implemented by each platform-specific subclass.
        """
        pass

    def display_hardware_info(self):
        """
        Print the collected hardware information in JSON format.
        """
        info = {
            "hostname": self.hostname,
            "ip": self.ip,
            "cpu": self.cpu,
            "memory": self.memory,
            "disk_size": self.disk_size,
        }
        print(json.dumps(info, indent=4))
