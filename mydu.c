/* name of the binary file to write/read */
const char *binary_file = "mydu.bin";

#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>

#define MAX_PATH_LEN 512

//struct to store each directory entry in the binary file
struct du_entry {
    long size_kb;
    char path[MAX_PATH_LEN];
};

/*recursively calculates the size of a directory in KB goes depth-first so subdirectories print before their parent*/
long calc_dir_size(const char *dirpath, int fd_bin)
{
    DIR *dir;
    struct dirent *entry;
    struct stat st;
    char fullpath[MAX_PATH_LEN];
    long total_size = 0;

    dir = opendir(dirpath);
    if (dir == NULL) {
        perror("opendir");
        return -1;
    }

    //get size of direcotry
    if (stat(dirpath, &st) == 0) {
        total_size += (st.st_blocks * 512) / 1024;
    }

    //go through all directory entries
    while ((entry = readdir(dir)) != NULL) {
        //skip . and .. to avoid inf. loop
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        //build file path
        snprintf(fullpath, MAX_PATH_LEN, "%s/%s", dirpath, entry->d_name);

        if (stat(fullpath, &st) != 0) {
            perror("stat");
            continue;
        }

        if (S_ISREG(st.st_mode)) {
            //get total
            total_size += (st.st_blocks * 512) / 1024;
        } else if (S_ISDIR(st.st_mode)) {

            //recursion into subdirectory
            long subdir_size = calc_dir_size(fullpath, fd_bin);
            if (subdir_size >= 0) {
                total_size += subdir_size;
            }
        }
    }

    closedir(dir);

    //print out total for the directory
    printf("%ld\t%s\n", total_size, dirpath);

    //save to binary file
    struct du_entry du;
    du.size_kb = total_size;
    strncpy(du.path, dirpath, MAX_PATH_LEN - 1);
    du.path[MAX_PATH_LEN - 1] = '\0';
    if (write(fd_bin, &du, sizeof(du)) < 0) {
        perror("write");
    }

    return total_size;
}

//reads the binary file and prints all the saved entries
int do_history(void)
{
    int fd;
    struct du_entry du;

    fd = open(binary_file, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return -1;
    }

    printf("Contents of binary file:\n");

    //keep reading structs until there are no more
    while (read(fd, &du, sizeof(du)) == (ssize_t)sizeof(du)) {
        printf("%ld\t%s\n", du.size_kb, du.path);
    }

    close(fd);
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc == 2 && strcmp(argv[1], "-b") == 0) {
        //history mode, just read and print the bin file
        return do_history();

    } else if (argc == 1 || argc == 2) {
        //directory size mode, default to current dir if no arg given
        const char *target = (argc == 2) ? argv[1] : ".";

        //make sure its a directory and not a file
        struct stat st;
        if (stat(target, &st) != 0) {
            perror("stat");
            return -1;
        }
        if (!S_ISDIR(st.st_mode)) {
            printf("%s: It is not a directory\n", target);
            return -1;
        }

        //open the bin file to save results as we go
        int fd_bin = open(binary_file, O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd_bin < 0) {
            perror("open");
            return -1;
        }

        calc_dir_size(target, fd_bin);

        close(fd_bin);

    } else {
        fprintf(stderr, "Usage (1): ./mydu [<directory>]\n");
        fprintf(stderr, "Usage (2): ./mydu [-b]\n");
        return -1;
    }

    return 0;
}