#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#define MAX_JPEG_SIZE (50ULL * 1024 * 1024)

bool check_jpg(uint8_t *buffer);
bool pick_input_file(char *buf, DWORD buf_size);
bool pick_output_folder(char *buf, DWORD buf_size);

int main(int argc, char *argv[])
{
    char input_file_buf[MAX_PATH];
    char output_dir_buf[MAX_PATH];
    char *input_file = NULL;
    char *output_dir = NULL;

    if (argc == 3)
    {
        input_file = argv[1];
        output_dir = argv[2];
    }
    else
    {

        if (!pick_input_file(input_file_buf, sizeof(input_file_buf)))
        {
            printf("No input file selected.\n");
            return 1;
        }

        if (!pick_output_folder(output_dir_buf, sizeof(output_dir_buf)))
        {
            printf("No output folder selected.\n");
            return 1;
        }

        input_file = input_file_buf;
        output_dir = output_dir_buf;
    }

    FILE *card = fopen(input_file, "rb");
    if (card == NULL)
    {
        printf("Could not open input file \"%s\".\n", input_file);
        return 2;
    }

    FILE *output_file = NULL;
    int file_count = 0;
    char file_name[512];
    uint8_t buffer[512];
    int size_buffer = sizeof(buffer);
    size_t bytes_read;
    unsigned long long current_file_bytes = 0;

    while ((bytes_read = fread(buffer, 1, size_buffer, card)) > 0)
    {
        if (check_jpg(buffer))
        {
            if (output_file != NULL)
            {
                if (fclose(output_file) != 0)
                {
                    printf("Error closing \"%s\".\n", file_name);
                    fclose(card);
                    return 3;
                }
            }
            int n = snprintf(file_name, sizeof(file_name), "%s/%03d.jpg", output_dir, file_count + 1);
            if (n >= (int)sizeof(file_name) || n < 0)
            {
                printf("Output path is too long or null\n");
                fclose(card);
                return 4;
            }

            output_file = fopen(file_name, "wb");
            if (output_file == NULL)
            {
                printf("Could not create \"%s\".\n", file_name);
                fclose(card);
                return 5;
            }

            current_file_bytes = 0;
            file_count++;
        }

        if (output_file != NULL && current_file_bytes < MAX_JPEG_SIZE)
        {
            if (fwrite(buffer, 1, bytes_read, output_file) != bytes_read)
            {
                printf("Error writing to \"%s\".\n", file_name);

                if (fclose(output_file) != 0)
                {
                    printf("Error closing \"%s\".\n", file_name);
                }

                fclose(card);
                return 6;
            }

            current_file_bytes += bytes_read;
        }
    }

    if (ferror(card))
    {
        printf("Error reading \"%s\".\n", input_file);

        if (output_file != NULL)
        {
            fclose(output_file);
        }

        fclose(card);
        return 7;
    }

    if (output_file != NULL)
    {
        if (fclose(output_file) != 0)
        {
            printf("Error closing \"%s\".\n", file_name);
            fclose(card);
            return 8;
        }
    }

    if (fclose(card) != 0)
    {
        printf("Error closing \"%s\".\n", input_file);
        return 9;
    }

    printf("Successfully recovered %d JPEG(s) into \"%s\".\n", file_count, output_dir);

    return 0;
}

bool check_jpg(uint8_t *buffer)
{
    return buffer[0] == 0xff &&
           buffer[1] == 0xd8 &&
           buffer[2] == 0xff &&
           (buffer[3] & 0xf0) == 0xe0;
}

bool pick_input_file(char *buf, DWORD buf_size)
{
    buf[0] = '\0';

    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL;
    ofn.lpstrFile = buf;
    ofn.nMaxFile = buf_size;
    ofn.lpstrFilter =
        "Disk / Raw Images (*.raw;*.img;*.vhd;*.dd)\0*.raw;*.img;*.vhd;*.dd\0"
        "All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrTitle = "Select the memory card / disk image to recover from";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_EXPLORER;

    return GetOpenFileNameA(&ofn) != 0;
}

bool pick_output_folder(char *buf, DWORD buf_size)
{
    buf[0] = '\0';

    BROWSEINFOA bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.hwndOwner = NULL;
    bi.lpszTitle = "Select the output folder for recovered JPEGs";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

    LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
    if (pidl == NULL)
    {
        return false;
    }

    bool ok = SHGetPathFromIDListA(pidl, buf) != 0;

    CoTaskMemFree(pidl);

    return ok && buf[0] != '\0';
}