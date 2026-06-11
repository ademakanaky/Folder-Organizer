#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#define MAPPING_COUNT (sizeof(mappings) / sizeof(mappings[0]))
#define STAT_COUNT    (sizeof(stats) / sizeof(stats[0]))

const char *get_extension(const char *filename) {
    const char *dot = strrchr(filename, '.');

    if (dot == NULL || dot == filename) {
        return "";
    }

    return dot + 1;
}

typedef struct {
    const char *extension;
    const char *category;
} ExtensionMap;

static const ExtensionMap mappings[] = {
    {"jpg", "Images"},
    {"jpeg", "Images"},
    {"png", "Images"},
    {"gif", "Images"},
    {"tiff", "Images"},
    {"bmp", "Images"},
    {"tif", "Images"},
    {"svg", "Images"},
    {"pdf", "PDFs"},
    {"mp3", "Audio"},
    {"wav", "Audio"},
    {"aac", "Audio"},
    {"m4a", "Audio"},
    {"mp4", "Videos"},
    {"webp", "Videos"},
    {"txt", "Text files"},
    {"md", "Text files"},
    {"xlsx", "Spreadsheets"},
    {"xls", "Spreadsheets"},
    {"csv", "Spreadsheets"},
    {"docx", "Documents"},
    {"doc", "Documents"},
    {"pptx", "Documents"},
    {"zip","Archives"},
    {"tar","Archives"},
    {"jar","Archives"},
    {"gz","Archives"},
    {"html","HTML files"},
    {"htm","HTML files"},
    {"css","HTML files"},
    {"js","HTML files"},
    {"woff2","HTML files"},
    {"c","Programming files"},
    {"h","Programming files"},
    {"py","Programming files"},
    {"java","Programming files"},
    {"php","Programming files"},
    {"sh","Programming files"},
    {"class","Programming files"},
    {"log","Log files"},
    {"xml","XML+JSON files"},
    {"json","XML+JSON files"},
    {"dmg","Installation files"},
    {"exe","Installation files"},
    {"apk","Installation files"},
    {"pkg","Installation files"},
    {"sql","SQL files"},
};

typedef struct {
    const char *name;
    int count;
} CategoryStat;

static CategoryStat stats[] = {
    {"Images", 0},
    {"PDFs", 0},
    {"Audio", 0},
    {"Videos", 0},
    {"Text files", 0},
    {"Spreadsheets", 0},
    {"Documents", 0},
    {"Archives", 0},
    {"HTML files", 0},
    {"Programming files", 0},
    {"Log files", 0},
    {"XML+JSON files", 0},
    {"Installation files", 0},
    {"SQL files", 0},
    {"No Extension", 0},
    {"Others", 0},
};

const char *get_category(const char *extension) {

    // if (strlen(extension) == 0) { // scans the entire string
    if (*extension == '\0') { // checks only the first character
        return "No Extension";
    }

    const size_t count = MAPPING_COUNT;

    for (size_t i = 0; i < count; i++) {
        if (strcmp(extension, mappings[i].extension) == 0) {
            return mappings[i].category;
        }
    }

    return "Others";
}

void ensure_directory_exists(const char *path)
{
    struct stat st;

    if (stat(path, &st) == 0) {
        if (!S_ISDIR(st.st_mode)) {
            fprintf(stderr, "%s exists but is not a directory\n",path);
        }

        return;
    }

    if (mkdir(path, 0755) == -1) {
        perror("mkdir");
    } else {
        printf("Created: %s\n", path);
    }
}

void lowercase(char *str)
{
    while (*str) {
        *str = (char)tolower((unsigned char)*str);
        str++;
    }
}

void increment_category_count(const char *category)
{
    const size_t count = STAT_COUNT;

    for (size_t i = 0; i < count; i++) {
        if (strcmp(category, stats[i].name) == 0) {
            stats[i].count++;
            return;
        }
    }
}

int main(const int argc, char *argv[]) {

    struct dirent *entry;
    int files_moved = 0;
    // Add dry run flag
    int dry_run = 0;
    const char *base_dir = NULL;

    if (argc == 2) {
        base_dir = argv[1];
    } else if (argc == 3 && strcmp(argv[1], "--dry-run") == 0) {
        dry_run = 1;
        base_dir = argv[2];
    } else {
        printf("Usage:\n");
        printf("  %s [directory]\n", argv[0]);
        printf("  %s --dry-run [directory]\n", argv[0]);
        return 1;
    }

    DIR *dir = opendir(base_dir);

    if (!dir) {
        fprintf(stderr, "Could not open directory: %s\n", base_dir);
        return 1;
    }

    FILE *log_file = NULL;

    if (! dry_run) {
        log_file = fopen("organizer.log", "a");

        if (!log_file) {
            printf("Could not open log file\n");
            perror("fopen");
            closedir(dir);
            return 1;
        }
    }

    while ((entry = readdir(dir)) != NULL) {

        // Skip '.' and '..' folders
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        // Skip Hidden Files
        if (entry->d_name[0] == '.') {
            continue;
        }

        const char *ext = get_extension(entry->d_name);
        char extension[64];

        strncpy(extension, ext, sizeof(extension));
        extension[sizeof(extension)-1] = '\0';

        lowercase(extension);

        const char *category = get_category(extension);
        char category_path[1024];
        char source_path[1024];
        char destination_path[1024];

        snprintf(source_path, sizeof(source_path), "%s/%s", base_dir, entry->d_name);

        struct stat st;
        // Skip Directories
        if (stat(source_path, &st) == 0 && S_ISDIR(st.st_mode)) {
            continue;
        }

        increment_category_count(category);
        snprintf(category_path, sizeof(category_path), "%s/%s", base_dir, category);

        if (!dry_run) {
            ensure_directory_exists(category_path);
        }

        snprintf(destination_path, sizeof(destination_path), "%s/%s/%s", base_dir, category, entry->d_name);

        printf("Source: %s\n", source_path);
        printf("Folder: %s\n", category_path);
        printf("Destination: %s\n", destination_path);

        if (strcmp(source_path, destination_path) == 0) {
            continue;
        }

        if (dry_run) {
            printf("About to move:\n%s\n->\n%s\n\n", source_path, destination_path);
        } else {
            // Move the files into their respective directories
            if (rename(source_path, destination_path) == -1) {
                perror("rename");
            } else {
                printf("Renamed: %s\n", source_path);
                files_moved++;
                fprintf(log_file, "%s -> %s\n", source_path, destination_path);
                fflush(log_file);
            }
        }
    }

    printf("\nProcessed %d files.\n", files_moved);

    const size_t count = STAT_COUNT;

    printf("\nCategory Summary:\n");

    for (size_t i = 0; i < count; i++) {
        if (stats[i].count > 0) {
            printf("%s: %d\n",
                   stats[i].name,
                   stats[i].count);
        }
    }

    if (log_file) {
        fclose(log_file);
    }

    closedir(dir);
    return 0;
}
