# Linux Firmware Debug Kit (lfdk)

Fork to fix for Ubuntu 24.04 LTS (Kernel 6.8), how to use:

1. sudo apt-get -y install libncurses-dev
2. make
3. sudo insmod bin/lfdd_drv.ko
4. sudo bin/lfdk

If you have any questions, please feel free to open an [issue](https://github.com/denir-li/lfdk2/issues) - Denir Li (<denir-li@users.noreply.github.com>).

## Next generation: DFDK

LFDK is continued as [DFDK (Denir Firmware Debug Kit)](https://github.com/denir-li/dfdk), which keeps the text UI and

* runs on Linux (also without a kernel module), FreeBSD, Haiku, Windows, UEFI, DOS and BIOS (GRUB)
* shows memory above 4GB and all 4KB of PCIe configuration space
* decodes PCI registers like `lspci -vvv`
* adds MSRs, ACPI/SMBIOS tables, SMBus/SPD, UEFI variables, Super I/O, the Intel TCO watchdog, searching, saving and comparing

New features go there. LFDK only gets fixes.

## Changes

* v2.0.5
  * Fixed that showing memory in the PCI hole below 4GB, such as `C0000000` or the PCIe configuration space, crashed LFDK or restarted the system (CentOS, RHEL) on machines with more than about 3GB of RAM
  * Writing to pages that the kernel keeps read only is ignored now, it crashed too
  * Writing to MMIO above the end of RAM works now
* v2.0.4: Kernel 6.8 (Ubuntu 24.04 LTS)


## Source:
* v0.1.0 - <http://sourceforge.net/projects/lfdk/> ,  [ioctl](https://git.kernel.org/cgit/linux/kernel/git/torvalds/linux.git/commit/?id=b19dd42faf413b4705d4adb38521e82d73fa4249 "Kernel 2.6.36") was removed in Kernel 2.6.36, reference from <http://blog.xuite.net/meloscheng/note/62155264> and <http://blog.chinaunix.net/uid-20543672-id-3015637.html> to fix lfdd/lfdd.c.
* v2.0.0 - <https://github.com/merckhung/lfdk1> , use unlocked_ioctl to replace ioctl in lfdd/lfdd.c and added new features.
* Firmware Debug Kit (FDK) - <https://github.com/merckhung/fdk> , it's Network Client-Server architecture and exchanging network packets with each other. <https://sites.google.com/site/merckhung/Home/firmwaredebugkit>

PS. The original author: Merck Hung (<merckhung@gmail.com>). This software is licensed under the terms of the **GNU General Public License version 2**, as published by the Free Software Foundation, and may be copied, distributed, and modified under those terms.

## Reference:
* <https://github.com/acelan/lfdk> : [asm/system.h](https://git.kernel.org/cgit/linux/kernel/git/torvalds/linux.git/commit/?id=f05e798ad4c09255f590f5b2c00a7ca6c172f983 "Kernel 3.4") was removed in Kernel 3.4
* copy_to_user() & copy_from_user() moved to [linux/uaccess.h](https://git.kernel.org/pub/scm/linux/kernel/git/stable/linux.git/tree/include/linux/uaccess.h?h=linux-4.12.y#n78 "Kernel 4.12") from Kernel 4.12
* <https://github.com/DesmondWu/lfdk1>
* <https://github.com/fcwu/lfdk>
* <http://rickey-nctu.blogspot.tw/2013/07/linux-firmware-debug-kit-on-ubuntu.html>
* <https://github.com/WadeChenX/lfdk2>
* <https://github.com/pciutils/pciids>
