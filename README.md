# Custom-OS

A minimal(bootable) operating system built using the OSDev Bare Bones tutorials.  
This project explores low-level systems programming.

---

## Overview

This is a simple 32-bit operating system written in C and Assembly.  

Through this project, I learnt :

- Kernel development fundamentals
- Boot process and linker configuration
- VGA text-mode I/O
- Cross-compilation toolchains

---

## Features

- GRUB bootloader support
- Cross-compiled using `i686-elf-gcc`
- Runs in QEMU or VirtualBox

---


## Requirements

You must use a cross-compiler. 
System GCC will not work correctly because it will try to link standard libraries, and its made for 64-bit architecture.

Required tools:

- `i686-elf-gcc`
- `i686-elf-as`
- `grub-mkrescue`
- `make`
- `qemu`

---

## Build

Build the kernel using `make all`
Build the iso using `make iso`

## Booting

`qemu-system-i386 -cdrom myos.iso`
