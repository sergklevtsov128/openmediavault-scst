# openmediavault-scst

**SCST iSCSI and Fibre Channel target plugin for OpenMediaVault**

Provides web interface management and DKMS installation for SCST (iSCSI and QLogic Fibre Channel target subsystem).

---

## Features
* Web UI management for SCST targets, LUNs, and initiators inside OpenMediaVault Workbench.
* Automated DKMS kernel module build and installation for SCST.
* Support for **iSCSI** and **QLogic Fibre Channel** target modes.

## Requirements
* **OpenMediaVault 7.x / 8.x**
* Linux kernel headers matching your running kernel (`linux-headers-$(uname -r)`) for DKMS compilation.

## Installation

Connect to your OpenMediaVault server via SSH as `root` and run the following commands:

    # 1. Download the release package
    wget https://github.com/sergklevtsov128/openmediavault-scst/releases/download/8.0-2/openmediavault-scst_8.0-2_all.deb

    # 2. Install the plugin and its dependencies
    apt-get update && apt-get install -y ./openmediavault-scst_8.0-2_all.deb

    # 3. Remove the downloaded installer file
    rm -f openmediavault-scst_8.0-2_all.deb

After installation completes, force-refresh your browser page (`Ctrl + Shift + R`) to load the updated OpenMediaVault web interface.
