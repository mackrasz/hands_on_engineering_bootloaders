#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tinycrypt/sha256.h"
#include "tinycrypt/ecc.h"
#include "tinycrypt/ecc_dsa.h"
#include "public_key.h"

int main(int argc, char** argv)
{
    if (argc<2)
    {
        printf("Usage: verify  <firmware.bin>");
        return -1;
    }

    FILE *file = fopen(argv[1], "rb");
    if (!file) {
        printf("Failed to open file: %s\n", argv[1]);
        return -1;
    }

    fseek(file, 0, SEEK_END);
    long filesize = ftell(file);
    fseek(file, 0, SEEK_SET);

    unsigned char *buffer = (unsigned char *)malloc(filesize);
    size_t read_bytes = fread(buffer, 1, filesize, file);
    if (read_bytes != filesize) {
        printf("Failed to read firmware file.\n");
        free(buffer);
        fclose(file);
        return -1;
    }

    fclose(file);

    size_t payload_len = read_bytes-64;

    struct tc_sha256_state_struct sha;
    uint8_t hash_calc[TC_SHA256_DIGEST_SIZE];

    (void)tc_sha256_init(&sha);
    (void)tc_sha256_update(&sha, buffer, payload_len);
    (void)tc_sha256_final(hash_calc, &sha);

    int rc = uECC_verify(
        FW_PUBKEY_P256,          
        hash_calc, 32,             
        buffer+payload_len,       
        uECC_secp256r1()
    );

    if (rc)
    {
        printf("Firmware verified\n");
    }
    else
    {
        printf("Firmware not verified\n");
    }
    return 0;
}