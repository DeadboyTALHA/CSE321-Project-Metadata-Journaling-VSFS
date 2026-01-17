#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#define BLOCK_SIZE 4096
#define JOURNAL_MAGIC 0x4A524E4C
#define REC_DATA 1
#define REC_COMMIT 2

struct journal_header {
  uint32_t magic;
  uint32_t nbytes_used;
};

struct rec_header {
  uint16_t type;
  uint16_t size;
};

struct data_record {
  struct rec_header hdr;
  uint32_t block_no;
  uint8_t  data[BLOCK_SIZE];
};

struct commit_record {
  struct rec_header hdr;
};

struct superblock {
  uint32_t magic;
  uint32_t block_size;
  uint32_t total_blocks;
  uint32_t inode_count;
  uint32_t journal_block;
  uint32_t inode_bitmap;
  uint32_t data_bitmap;
  uint32_t inode_start;
  uint32_t data_start;
  uint8_t _pad[128 - 9 * 4];
};

struct inode {
  uint16_t type;
  uint16_t links;
  uint32_t size;
  uint32_t direct[8];
  uint32_t ctime;
  uint32_t mtime;
  uint8_t _pad[128 - (2 + 2 + 4 + 8*4 + 4 + 4)];
};

struct dirent {
  uint32_t inode;
  char name[28];
};

static void read_block(FILE *f, uint32_t blk, void *buf) {
  fseek(f, blk * BLOCK_SIZE, SEEK_SET);
  fread(buf, BLOCK_SIZE, 1, f);
}

static void write_block(FILE *f, uint32_t blk, const void *buf) {
  fseek(f, blk * BLOCK_SIZE, SEEK_SET);
  fwrite(buf, BLOCK_SIZE, 1, f);
}

static int bitmap_test(uint8_t *bm, int i) {
  return (bm[i / 8] >> (i % 8)) & 1;
}

static void bitmap_set(uint8_t *bm, int i) {
  bm[i / 8] |= (1 << (i % 8));
}

static void do_create(FILE *disk, const char *name) {
  struct superblock sb;
  read_block(disk, 0, &sb);

  struct journal_header jh;
  read_block(disk, sb.journal_block, &jh);
  if (jh.magic != JOURNAL_MAGIC) {
    jh.magic = JOURNAL_MAGIC;
    jh.nbytes_used = sizeof(jh);
  }

  uint8_t ibitmap[BLOCK_SIZE];
  read_block(disk, sb.inode_bitmap, ibitmap);

  int inum = -1;
  for (uint32_t i = 1; i < sb.inode_count; i++) {
    if (!bitmap_test(ibitmap, i)) {
      inum = i;
      bitmap_set(ibitmap, i);
      break;
    }
  }
  if (inum < 0) {
    return;
  }

  uint32_t root_blk = sb.inode_start;
  uint8_t root_buf[BLOCK_SIZE];
  read_block(disk, root_blk, root_buf);
  struct inode *root = (struct inode *)root_buf;

  uint8_t dirblk[BLOCK_SIZE];
  read_block(disk, root->direct[0], dirblk);

  struct dirent *ents = (struct dirent *)dirblk;
  int slot = -1;
  for (int i = 2; i < BLOCK_SIZE / sizeof(struct dirent); i++) {
    if (ents[i].inode == 0) {
      slot = i;
      break;
    }
  }
  if (slot < 0) {
    return;
  }

  ents[slot].inode = inum;
  strncpy(ents[slot].name, name, 27);
  ents[slot].name[27] = '\0';

  root->size = (slot + 1) * sizeof(struct dirent);
  root->mtime = (uint32_t)time(NULL);

  uint32_t itblk = sb.inode_start + (inum * 128) / BLOCK_SIZE;
  uint8_t itbuf[BLOCK_SIZE];
  read_block(disk, itblk, itbuf);

  struct inode *ni = (struct inode *)(itbuf + (inum * 128) % BLOCK_SIZE);

  memset(ni, 0, sizeof(*ni));
  ni->type = 1;
  ni->links = 1;
  ni->size = 0;
  ni->ctime = ni->mtime = (uint32_t)time(NULL);

  uint32_t off = jh.nbytes_used;
  uint32_t base = sb.journal_block * BLOCK_SIZE;

  struct data_record dr;
  dr.hdr.type = REC_DATA;
  dr.hdr.size = sizeof(dr);

  fseek(disk, base + off, SEEK_SET);
  dr.block_no = sb.inode_bitmap;
  memcpy(dr.data, ibitmap, BLOCK_SIZE);
  fwrite(&dr, sizeof(dr), 1, disk);
  off += sizeof(dr);

  fseek(disk, base + off, SEEK_SET);
  dr.block_no = root->direct[0];
  memcpy(dr.data, dirblk, BLOCK_SIZE);
  fwrite(&dr, sizeof(dr), 1, disk);
  off += sizeof(dr);

  fseek(disk, base + off, SEEK_SET);
  dr.block_no = itblk;
  memcpy(dr.data, itbuf, BLOCK_SIZE);
  fwrite(&dr, sizeof(dr), 1, disk);
  off += sizeof(dr);

  fseek(disk, base + off, SEEK_SET);
  dr.block_no = root_blk;
  memcpy(dr.data, root_buf, BLOCK_SIZE);
  fwrite(&dr, sizeof(dr), 1, disk);
  off += sizeof(dr);

  struct commit_record cr;
  cr.hdr.type = REC_COMMIT;
  cr.hdr.size = sizeof(cr);

  fwrite(&cr, sizeof(cr), 1, disk);
  off += sizeof(cr);

  jh.nbytes_used = off;
  write_block(disk, sb.journal_block, &jh);
}

static void do_install(FILE *disk) {
  struct superblock sb;
  read_block(disk, 0, &sb);

  struct journal_header jh;
  read_block(disk, sb.journal_block, &jh);
  if (jh.magic != JOURNAL_MAGIC) {
    return;
  }

  uint32_t base = sb.journal_block * BLOCK_SIZE;
  uint32_t off = sizeof(jh);

  struct data_record pending[64];
  int pend = 0;

  while (off + sizeof(struct rec_header) <= jh.nbytes_used) {
    struct rec_header rh;
    fseek(disk, base + off, SEEK_SET);
    fread(&rh, sizeof(rh), 1, disk);

    if (rh.type == REC_DATA) {
      fseek(disk, base + off, SEEK_SET);
      fread(&pending[pend++], sizeof(struct data_record), 1, disk);
    } else if (rh.type == REC_COMMIT) {
        for (int i = 0; i < pend; i++)
          write_block(disk, pending[i].block_no, pending[i].data);
        pend = 0;
    }
    off += rh.size;
  }

  jh.nbytes_used = sizeof(jh);
  write_block(disk, sb.journal_block, &jh);
}

int main(int argc, char **argv) {
  if (argc < 2) {
    return 1;
  }

  FILE *f = fopen("vsfs.img", "r+b");
  if (!f) {
    return 1;
  }

  if (!strcmp(argv[1], "create") && argc == 3) {
    do_create(f, argv[2]);
  } else if (!strcmp(argv[1], "install")) {
    do_install(f);
  }

  fclose(f);
  return 0;
}
