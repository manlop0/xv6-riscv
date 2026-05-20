#define _FILE_OFFSET_BITS 64
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <endian.h>
#include <sys/stat.h>
#include <time.h>

#pragma pack(push, 1)

struct ext2_super_block {
    uint32_t s_inodes_count;      // 0
    uint32_t s_blocks_count;      // 4
    uint32_t s_r_blocks_count;    // 8
    uint32_t s_free_blocks_count; // 12
    uint32_t s_free_inodes_count; // 16
    uint32_t s_first_data_block;  // 20
    uint32_t s_log_block_size;    // 24
    uint32_t s_log_frag_size;     // 28
    uint32_t s_blocks_per_group;  // 32
    uint32_t s_frags_per_group;   // 36
    uint32_t s_inodes_per_group;  // 40
    uint32_t s_mtime;             // 44
    uint32_t s_wtime;             // 48
    uint16_t s_mnt_count;         // 52
    uint16_t s_max_mnt_count;     // 54
    uint16_t s_signature;         // 56
    uint16_t s_fs_state;          // 58
    uint16_t s_errors;            // 60
    uint16_t s_minor_ver;         // 62
    uint32_t s_lastcheck;         // 64
    uint32_t s_checkinterval;     // 68
    uint32_t s_creator_os;        // 72
    uint32_t s_major_ver;         // 76
    uint16_t s_r_user;            // 80
    uint16_t s_r_group;           // 82
    uint32_t s_first_inode;       // 84
    uint16_t s_inode_size;        // 88
};

struct ext2_group_desc {
    uint32_t bg_block_bitmap;       // 0
    uint32_t bg_inode_bitmap;       // 4
    uint32_t bg_inode_table;        // 8
    uint16_t bg_free_blocks_count;  // 12
    uint16_t bg_free_inodes_count;  // 14
    uint16_t bg_used_dirs_count;    // 16
    uint16_t bg_unused[7];          // 18
};

struct ext2_inode {
    uint16_t i_mode;              // 0
    uint16_t i_uid;               // 2   
    uint32_t i_size;              // 4
    uint32_t i_atime;             // 8
    uint32_t i_ctime;             // 12
    uint32_t i_mtime;             // 16
    uint32_t i_dtime;             // 20
    uint16_t i_gid;               // 24
    uint16_t i_links_count;       // 26
    uint32_t i_sectors_count;     // 28
    uint32_t i_flags;             // 32
    uint32_t i_ossv1;             // 36
    uint32_t i_block[15];         // 40
    uint32_t i_generation;        // 100
    uint32_t i_file_acl;          // 104
    uint32_t i_dir_acl;           // 108
    uint32_t i_faddr;             // 112
    uint8_t  i_ossv[12];          // 116
};

#pragma pack(pop)

int fd_img = -1;
uint32_t block_size = 0;
uint32_t inodes_per_group = 0;
uint16_t inode_size = 0;
uint32_t first_data_block = 0;

void read_ext2_params(int fd) {
    struct ext2_super_block sb;
    if (pread(fd, &sb, sizeof(sb), 1024) != sizeof(sb)) {
        perror("Error reading superblock");
        exit(EXIT_FAILURE);
    }
    
    if (le16toh(sb.s_signature) != 0xEF53) {
        fprintf(stderr, "Invalid ext2 signature\n");
        exit(EXIT_FAILURE);
    }

    block_size = 1024 << le32toh(sb.s_log_block_size);
    inodes_per_group = le32toh(sb.s_inodes_per_group);
    first_data_block = le32toh(sb.s_first_data_block);

    uint32_t version = le32toh(sb.s_major_ver);
    if (version >= 1) {
        inode_size = le16toh(sb.s_inode_size);
    } else {
        inode_size = 128;
    }
}

void get_inode(int fd, uint32_t inode_num, struct ext2_inode *inode) {
    uint32_t group = (inode_num - 1) / inodes_per_group;
    uint32_t index = (inode_num - 1) % inodes_per_group;
    
    struct ext2_group_desc bg;
    off_t bg_offset = (first_data_block + 1) * block_size + group * sizeof(bg);
    
    if (pread(fd, &bg, sizeof(bg), bg_offset) != sizeof(bg)) {
        perror("Error reading Group Descriptor");
        exit(EXIT_FAILURE);
    }
    
    off_t inode_offset = (off_t)le32toh(bg.bg_inode_table) * block_size + index * inode_size;
    if (pread(fd, inode, sizeof(*inode), inode_offset) != sizeof(*inode)) {
        perror("Error reading Inode");
        exit(EXIT_FAILURE);
    }
}

uint32_t get_phys_block(int fd, struct ext2_inode *inode, uint32_t l_blk) {
    uint32_t ptrs_per_blk = block_size / 4;
    
    if (l_blk < 12) return le32toh(inode->i_block[l_blk]);
    l_blk -= 12;

    if (l_blk < ptrs_per_blk) {
        uint32_t p1 = le32toh(inode->i_block[12]);
        if (!p1) return 0;
        uint32_t buf[ptrs_per_blk];
        pread(fd, buf, block_size, (off_t)p1 * block_size);
        return le32toh(buf[l_blk]);
    }
    l_blk -= ptrs_per_blk;

    if (l_blk < ptrs_per_blk * ptrs_per_blk) {
        uint32_t p2 = le32toh(inode->i_block[13]);
        if (!p2) return 0;
        uint32_t buf[ptrs_per_blk];
        pread(fd, buf, block_size, (off_t)p2 * block_size);
        uint32_t p1 = le32toh(buf[l_blk / ptrs_per_blk]);
        if (!p1) return 0;
        pread(fd, buf, block_size, (off_t)p1 * block_size);
        return le32toh(buf[l_blk % ptrs_per_blk]);
    }
    l_blk -= ptrs_per_blk * ptrs_per_blk;

    if (l_blk < ptrs_per_blk * ptrs_per_blk * ptrs_per_blk) {
        uint32_t p3 = le32toh(inode->i_block[14]);
        if (!p3) return 0;
        uint32_t buf[ptrs_per_blk];
        pread(fd, buf, block_size, (off_t)p3 * block_size);
        uint32_t p2 = le32toh(buf[l_blk / (ptrs_per_blk * ptrs_per_blk)]);
        if (!p2) return 0;
        pread(fd, buf, block_size, (off_t)p2 * block_size);
        uint32_t p1 = le32toh(buf[(l_blk / ptrs_per_blk) % ptrs_per_blk]);
        if (!p1) return 0;
        pread(fd, buf, block_size, (off_t)p1 * block_size);
        return le32toh(buf[l_blk % ptrs_per_blk]);
    }
    return 0;
}

void cmd_info(int fd, uint32_t inode_num) {
    struct ext2_inode in;
    get_inode(fd, inode_num, &in);
    
    uint16_t mode = le16toh(in.i_mode);
    uint64_t size = le32toh(in.i_size);
    if ((mode & 0xF000) == 0x8000) {
        size |= ((uint64_t)le32toh(in.i_dir_acl) << 32);
    }

    time_t a_time = le32toh(in.i_atime);
    time_t m_time = le32toh(in.i_mtime);
    time_t c_time = le32toh(in.i_ctime);

    printf("=== Inode %u Meta ===\n", inode_num);
    printf("Mode (octal): %06o\n", mode);
    printf("UID: %u, GID: %u\n", le16toh(in.i_uid), le16toh(in.i_gid));
    printf("Size: %lu bytes\n", size);
    printf("Links count: %u\n", le16toh(in.i_links_count));
    printf("Sectors count: %u\n", le32toh(in.i_sectors_count));
    
    char timebuf[64];
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", localtime(&a_time));
    printf("Access time : %s\n", timebuf);
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", localtime(&m_time));
    printf("Modify time : %s\n", timebuf);
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", localtime(&c_time));
    printf("Change time : %s\n", timebuf);
    
    printf("\n--- Block Pointers ---\n");
    for (int i = 0; i < 15; i++) {
        uint32_t ptr = le32toh(in.i_block[i]);
        if (i < 12) printf("Direct %2d     : %u\n", i, ptr);
        else if (i == 12) printf("Indirect 1x   : %u\n", ptr);
        else if (i == 13) printf("Indirect 2x   : %u\n", ptr);
        else if (i == 14) printf("Indirect 3x   : %u\n", ptr);
    }
}

void cmd_cat(int fd, uint32_t inode_num) {
    struct ext2_inode in;
    get_inode(fd, inode_num, &in);
    
    uint64_t size = le32toh(in.i_size);
    if ((le16toh(in.i_mode) & 0xF000) == 0x8000) {
        size |= ((uint64_t)le32toh(in.i_dir_acl) << 32);
    }

    uint64_t bytes_left = size;
    uint32_t l_blk = 0;
    char *buf = malloc(block_size);
    char *zero_buf = calloc(1, block_size);

    while (bytes_left > 0) {
        uint32_t p_blk = get_phys_block(fd, &in, l_blk);
        uint32_t to_write = (bytes_left < block_size) ? bytes_left : block_size;

        if (p_blk == 0) {
            fwrite(zero_buf, 1, to_write, stdout);
        } else {
            pread(fd, buf, block_size, (off_t)p_blk * block_size);
            fwrite(buf, 1, to_write, stdout);
        }
        bytes_left -= to_write;
        l_blk++;
    }
    
    free(buf);
    free(zero_buf);
}

void cmd_ls() {
    while (1) {
        uint32_t inode;
        uint16_t rec_len;
        uint8_t name_len, file_type;

        if (fread(&inode, 1, 4, stdin) != 4) break;
        if (fread(&rec_len, 1, 2, stdin) != 2) break;
        if (fread(&name_len, 1, 1, stdin) != 1) break;
        if (fread(&file_type, 1, 1, stdin) != 1) break;

        inode = le32toh(inode);
        rec_len = le16toh(rec_len);

        if (rec_len == 0) break;

        char name[256] = {0};
        if (name_len > 0) fread(name, 1, name_len, stdin);

        if (inode != 0) {
            printf("Inode: %-10u | Type: %u | Name: %s\n", inode, file_type, name);
        }

        int skip = rec_len - 8 - name_len;
        while (skip > 0) { fgetc(stdin); skip--; }
    }
}

void print_usage(const char *prog_name) {
    fprintf(stderr, "Использование:\n");
    fprintf(stderr, "  %s info <образ_или_устройство> <inode>\n", prog_name);
    fprintf(stderr, "  %s cat <образ_или_устройство> <inode>\n", prog_name);
    fprintf(stderr, "  ... | %s ls\n", prog_name);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }
    
    char *cmd = argv[1];
    
    if (strcmp(cmd, "ls") == 0) {
        cmd_ls();
        return 0;
    }
    
    if (argc < 4) {
        print_usage(argv[0]);
        return 1;
    }
    
    char *img_path = argv[2];
    uint32_t inode_num = atoi(argv[3]);
    
    fd_img = open(img_path, O_RDONLY);
    if (fd_img < 0) { 
        perror("Error opening image"); 
        return 1; 
    }
    
    read_ext2_params(fd_img);
    
    if (strcmp(cmd, "info") == 0) {
        cmd_info(fd_img, inode_num);
    } else if (strcmp(cmd, "cat") == 0) {
        cmd_cat(fd_img, inode_num);
    } else {
        print_usage(argv[0]);
        close(fd_img);
        return 1;
    }

    close(fd_img);
    return 0;
}