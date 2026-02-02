# I completed my CSE321(Operating Systems) project at BRAC University in January 2026 (Semester: Fall 2025). 
We were given a pre-built disk image named ```vsfs.img``` containing a small VSFS (Very Simple File System) - like file system. 
We added metadata journaling so that file-system metadata updates can be made crash-consistent. 
We were also given a sample program ```mkfs.c``` that helped us create the disk image. 
We implemented a program named ```journal.c``` that edits the disk image directly to perform metadata journaling. 
We were provided another program ```validator``` which we used to check whether our file system is consistent at any point of time. 
We had to confirm whether the originally created file system is consistent by running the validator once. 

After a successful create or install, the image is structurally consistent:
1. inode bitmap matches which inode slots are in use
2. directory entries reference allocated inodes
3. no invalid block numbers, no duplicates, no dangling references
