#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <stdint.h>

#include <sys/inotify.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>

#define NAME_MAX 255
// #define BUF_SIZE sizeof(struct inotify_event) + NAME_MAX + 1
#define BUF_SIZE 4028
#define REP_CHAR "-----------------------------------------"

static int print_dir_tree_rec(const char *path, int depth) {
    DIR *dir_ptr = opendir(path);
    if (dir_ptr == NULL) {
        perror("opendir");
        return -1;
    }

    struct dirent *re_dptr;
    while ((re_dptr = readdir(dir_ptr)) != NULL) {
        if (strcmp(re_dptr->d_name, ".") == 0 || 
            strcmp(re_dptr->d_name, "..") == 0) {
            continue;
        }

        printf("%.*s%s\n", depth * 2, REP_CHAR, re_dptr->d_name);

        if (re_dptr->d_type == DT_DIR) {
            char *current_path = malloc (sizeof(char) * NAME_MAX);
            snprintf(current_path, NAME_MAX, "%s/%s", path, re_dptr->d_name);
            print_dir_tree_rec(current_path, depth+1);
            free(current_path);
        }   
    }
    closedir(dir_ptr);
    return 0;
}

int print_dir_tree(const char *path) {
    printf("Path: %s\n\n", path);

    return print_dir_tree_rec(path, 0);
}

int main(int argc, char** argv) {
    int fd = inotify_init();
    if (fd < 0) {
        perror("inotify_init");
        exit(1);
    }
    
    const char* HOME = getenv("HOME");
    char *path = malloc(sizeof(char) * NAME_MAX);
    
    if (argc == 1) {
        getcwd(path, NAME_MAX);
    }
    else {
        path = argv[1];
        if (path[0] == '~') {
            char *n_path = malloc(sizeof(char) * NAME_MAX);
            path = path + 1;
            snprintf(n_path, NAME_MAX, "%s%s", HOME, path);

            path = n_path;
        }
    }
    
    path = realpath(path, NULL);
    if (path == NULL) {
        perror("realpath");
    }
    
    int wd = inotify_add_watch(fd, path, 
            IN_ATTRIB | IN_CREATE | IN_DELETE | IN_MODIFY | IN_MOVE);
    if (wd < 0) {
        perror("inotify_add_watch");
        exit(1);
    }

    char _Alignas(_Alignof(struct inotify_event)) buf[BUF_SIZE];
    int length = 0;
    
    struct inotify_event *event;
    while (1) {
        length = read(fd, buf, sizeof buf);
        if (length <= 0) {
            perror("read");
        }
        for (char *ptr = buf; ptr < buf + length;
            ptr += sizeof(struct inotify_event) +  event->len) {
            event = (struct inotify_event *)ptr;

            if (event->mask & IN_ATTRIB) {
                printf("Metadata changed: %s\n", event->name);
            }
            if (event->mask & IN_CREATE) {
                printf("File created: %s\n", event->name);
            }
            if (event->mask & IN_DELETE) {
                printf("File deleted: %s\n", event->name);
            }
            if (event->mask & IN_MODIFY) {
                printf("File modified: %s\n", event->name);
            }
            if (event->mask & IN_MOVE) {
                printf("File moved: %s\n", event->name);
            }
        }
    }
    return 0;
}