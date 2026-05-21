# VSFS Metadata Journaling Project

## Overview

This project was developed as part of the CSE321 (Operating Systems) course at BRAC University during Fall 2025 (completed in January 2026).

We worked on a pre-built disk image named `vsfs.img`, which contains a Very Simple File System (VSFS)-like structure. The main objective of this project was to enhance the file system with **metadata journaling** to ensure crash consistency during file system operations.

---

## Project Description

In a real operating system, file system metadata updates (such as inode updates, directory changes, and block allocation) must remain consistent even in the event of a crash. To address this, we implemented a journaling mechanism that logs metadata changes before applying them to the file system.

We were provided with:
- A disk image (`vsfs.img`)
- A file system creation tool (`mkfs.c`)
- A validation tool (`validator`)

Our main task was to implement:
- `journal.c` → Handles metadata journaling directly on the disk image

---

## Features Implemented

- Metadata journaling for crash consistency
- Safe update mechanism for file system structures
- Ensures atomicity of file system metadata operations
- Maintains consistency between:
  - Inode bitmap and allocated inodes
  - Directory entries and inode references
  - Block allocations (no invalid, duplicate, or dangling blocks)
- Verification using provided `validator` tool

---

## System Consistency Rules

After successful creation or updates, the file system must remain consistent:

1. The inode bitmap correctly reflects allocated and free inodes  
2. All directory entries reference valid and allocated inodes  
3. No invalid block numbers exist  
4. No duplicate block allocations occur  
5. No dangling references are present  

---

## Files in This Project

- `vsfs.img` → Pre-built disk image containing VSFS structure  
- `mkfs.c` → Program to initialize/create the file system image  
- `journal.c` → Our implementation of metadata journaling  
- `validator` → Tool to verify file system consistency  

---

## How It Works

1. The disk image is initialized using `mkfs.c`
2. `journal.c` is used to log metadata changes before applying them
3. Changes are safely committed to the disk image
4. `validator` is executed to ensure the file system remains consistent at all times

---

## Team Members

This project was completed by:

- Farhan Ahmed  
- Md. Minhazul Mowla (GitHub Repository Owner)  
- Aditya Chowdhury Adi  

---

## Outcome

This project demonstrates how journaling can be used to maintain crash consistency in file systems by ensuring that metadata updates are safely recorded and recoverable in case of system failure.

---

## Course Information

- Course: CSE321 (Operating Systems)  
- Institution: BRAC University  
- Semester: Fall 2025  
- Completion: January 2026
