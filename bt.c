#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/aes.h>
#include <openssl/rand.h>
#include <openssl/evp.h>
#include <time.h>

#define MAX_SERVICE 100
#define MAX_USERNAME 100
#define MAX_PASSWORD 100
#define MAX_ENTRIES 100
#define KEY_LENGTH 32
#define IV_LENGTH 16

typedef struct
{
    char service[MAX_SERVICE];
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
} PasswordEntry;

typedef struct
{
    PasswordEntry entries[MAX_ENTRIES];
    int count;
} PasswordManager;

void derive_key(const char *password, unsigned char *key, unsigned char *iv)
{
    const unsigned char salt[] = "somesalt"; // In production, use random salt
    EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                   (unsigned char *)password, strlen(password), 100000, key, iv);
}

void encrypt_data(const char *plaintext, unsigned char *key, unsigned char *iv,
                  unsigned char *ciphertext, int *ciphertext_len)
{
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    int len;
    int plaintext_len = strlen(plaintext) + 1;

    EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv);
    EVP_EncryptUpdate(ctx, ciphertext, &len, (unsigned char *)plaintext, plaintext_len);
    *ciphertext_len = len;
    EVP_EncryptFinal_ex(ctx, ciphertext + len, &len);
    *ciphertext_len += len;
    EVP_CIPHER_CTX_free(ctx);
}

void decrypt_data(const unsigned char *ciphertext, int ciphertext_len,
                  unsigned char *key, unsigned char *iv, char *plaintext)
{
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    int len;
    int plaintext_len;

    EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv);
    EVP_DecryptUpdate(ctx, (unsigned char *)plaintext, &len, ciphertext, ciphertext_len);
    plaintext_len = len;
    EVP_DecryptFinal_ex(ctx, (unsigned char *)plaintext + len, &len);
    plaintext_len += len;
    plaintext[plaintext_len] = '\0';
    EVP_CIPHER_CTX_free(ctx);
}

void generate_password(char *password, int length)
{
    const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#$%^&*()";
    int charset_size = strlen(charset);
    srand(time(NULL));

    for (int i = 0; i < length; i++)
    {
        password[i] = charset[rand() % charset_size];
    }
    password[length] = '\0';
}

void save_passwords(PasswordManager *pm, const char *filename, const char *master_password)
{
    unsigned char key[KEY_LENGTH], iv[IV_LENGTH];
    derive_key(master_password, key, iv);

    FILE *file = fopen(filename, "wb");
    if (!file)
    {
        printf("Error opening file for writing!\n");
        return;
    }

    char buffer[1024];
    snprintf(buffer, sizeof(buffer), "%d\n", pm->count);
    for (int i = 0; i < pm->count; i++)
    {
        snprintf(buffer + strlen(buffer), sizeof(buffer) - strlen(buffer),
                 "%s:%s:%s\n", pm->entries[i].service, pm->entries[i].username, pm->entries[i].password);
    }

    unsigned char ciphertext[1024];
    int ciphertext_len;
    encrypt_data(buffer, key, iv, ciphertext, &ciphertext_len);

    fwrite(&ciphertext_len, sizeof(int), 1, file);
    fwrite(ciphertext, 1, ciphertext_len, file);
    fclose(file);
}

int load_passwords(PasswordManager *pm, const char *filename, const char *master_password)
{
    unsigned char key[KEY_LENGTH], iv[IV_LENGTH];
    derive_key(master_password, key, iv);

    FILE *file = fopen(filename, "rb");
    if (!file)
        return 0;

    int ciphertext_len;
    fread(&ciphertext_len, sizeof(int), 1, file);
    unsigned char ciphertext[1024];
    fread(ciphertext, 1, ciphertext_len, file);
    fclose(file);

    char plaintext[1024];
    decrypt_data(ciphertext, ciphertext_len, key, iv, plaintext);

    pm->count = 0;
    char *line = strtok(plaintext, "\n");
    if (line)
        pm->count = atoi(line);

    for (int i = 0; i < pm->count && i < MAX_ENTRIES; i++)
    {
        line = strtok(NULL, "\n");
        if (!line)
            break;

        char *service = strtok(line, ":");
        char *username = strtok(NULL, ":");
        char *password = strtok(NULL, ":");

        if (service && username && password)
        {
            strncpy(pm->entries[i].service, service, MAX_SERVICE - 1);
            strncpy(pm->entries[i].username, username, MAX_USERNAME - 1);
            strncpy(pm->entries[i].password, password, MAX_PASSWORD - 1);
        }
    }
    return 1;
}

void add_password(PasswordManager *pm, const char *service, const char *username, const char *password)
{
    if (pm->count >= MAX_ENTRIES)
    {
        printf("Password manager is full!\n");
        return;
    }
    strncpy(pm->entries[pm->count].service, service, MAX_SERVICE - 1);
    strncpy(pm->entries[pm->count].username, username, MAX_USERNAME - 1);
    strncpy(pm->entries[pm->count].password, password, MAX_PASSWORD - 1);
    pm->count++;
}

void get_password(PasswordManager *pm, const char *service)
{
    for (int i = 0; i < pm->count; i++)
    {
        if (strcmp(pm->entries[i].service, service) == 0)
        {
            printf("Service: %s\nUsername: %s\nPassword: %s\n",
                   pm->entries[i].service, pm->entries[i].username, pm->entries[i].password);
            return;
        }
    }
    printf("Service not found!\n");
}

void list_services(PasswordManager *pm)
{
    if (pm->count == 0)
    {
        printf("No services stored!\n");
        return;
    }
    printf("Stored services:\n");
    for (int i = 0; i < pm->count; i++)
    {
        printf("- %s\n", pm->entries[i].service);
    }
}

int main()
{
    PasswordManager pm = {.count = 0};
    char master_password[100];
    char filename[] = "passwords.dat";

    printf("Enter master password: ");
    fgets(master_password, sizeof(master_password), stdin);
    master_password[strcspn(master_password, "\n")] = 0;

    load_passwords(&pm, filename, master_password);

    while (1)
    {
        printf("\nPassword Manager\n");
        printf("1. Add new password\n");
        printf("2. Get password\n");
        printf("3. Generate password\n");
        printf("4. List all services\n");
        printf("5. Exit\n");
        printf("Choose an option (1-5): ");

        char choice[10];
        fgets(choice, sizeof(choice), stdin);

        if (choice[0] == '1')
        {
            char service[MAX_SERVICE], username[MAX_USERNAME], password[MAX_PASSWORD];
            printf("Enter service name: ");
            fgets(service, sizeof(service), stdin);
            service[strcspn(service, "\n")] = 0;

            printf("Enter username: ");
            fgets(username, sizeof(username), stdin);
            username[strcspn(username, "\n")] = 0;

            printf("Use custom password? (y/n): ");
            char custom[10];
            fgets(custom, sizeof(custom), stdin);

            if (custom[0] == 'y' || custom[0] == 'Y')
            {
                printf("Enter password: ");
                fgets(password, sizeof(password), stdin);
                password[strcspn(password, "\n")] = 0;
            }
            else
            {
                generate_password(password, 16);
                printf("Generated password: %s\n", password);
            }
            add_password(&pm, service, username, password);
            save_passwords(&pm, filename, master_password);
        }
        else if (choice[0] == '2')
        {
            char service[MAX_SERVICE];
            printf("Enter service name: ");
            fgets(service, sizeof(service), stdin);
            service[strcspn(service, "\n")] = 0;
            get_password(&pm, service);
        }
        else if (choice[0] == '3')
        {
            char password[MAX_PASSWORD];
            int length;
            printf("Enter password length (default 16): ");
            scanf("%d", &length);
            getchar(); // Clear newline
            generate_password(password, length > 0 ? length : 16);
            printf("Generated password: %s\n", password);
        }
        else if (choice[0] == '4')
        {
            list_services(&pm);
        }
        else if (choice[0] == '5')
        {
            printf("Exiting...\n");
            break;
        }
        else
        {
            printf("Invalid option!\n");
        }
    }

    return 0;
}