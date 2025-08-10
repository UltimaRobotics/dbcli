
#include "ssh_generator.h"
#include <iostream>
#include <fstream>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/bn.h>
#include <sys/stat.h>

SSHGenerator::SSHGenerator() : keyPair(nullptr) {
    OpenSSL_add_all_algorithms();
    ERR_load_crypto_strings();
}

SSHGenerator::~SSHGenerator() {
    cleanup();
}

bool SSHGenerator::generateKeyPair(const std::string& keyName, int keySize) {
    cleanup(); // Clean up any existing key
    
    if (!generateRSAKey(keySize)) {
        std::cerr << "Error: Failed to generate RSA key pair" << std::endl;
        return false;
    }
    
    std::cout << "Generated " << keySize << "-bit RSA key pair: " << keyName << std::endl;
    return true;
}

bool SSHGenerator::savePrivateKey(const std::string& filename, const std::string& passphrase) {
    if (!keyPair) {
        std::cerr << "Error: No key pair generated" << std::endl;
        return false;
    }
    
    FILE* privateKeyFile = fopen(filename.c_str(), "wb");
    if (!privateKeyFile) {
        std::cerr << "Error: Cannot create private key file: " << filename << std::endl;
        return false;
    }
    
    bool success = false;
    if (passphrase.empty()) {
        success = PEM_write_PrivateKey(privateKeyFile, keyPair, nullptr, nullptr, 0, nullptr, nullptr);
    } else {
        success = PEM_write_PrivateKey(privateKeyFile, keyPair, EVP_des_ede3_cbc(),
                                     (unsigned char*)passphrase.c_str(), passphrase.length(),
                                     nullptr, nullptr);
    }
    
    fclose(privateKeyFile);
    
    if (!success) {
        std::cerr << "Error: Failed to write private key file" << std::endl;
        return false;
    }
    
    // Set proper permissions (owner read/write only)
    chmod(filename.c_str(), 0600);
    
    std::cout << "Private key saved to: " << filename << std::endl;
    return true;
}

bool SSHGenerator::savePublicKey(const std::string& filename) {
    if (!keyPair) {
        std::cerr << "Error: No key pair generated" << std::endl;
        return false;
    }
    
    FILE* publicKeyFile = fopen(filename.c_str(), "wb");
    if (!publicKeyFile) {
        std::cerr << "Error: Cannot create public key file: " << filename << std::endl;
        return false;
    }
    
    bool success = PEM_write_PUBKEY(publicKeyFile, keyPair);
    
    fclose(publicKeyFile);
    
    if (!success) {
        std::cerr << "Error: Failed to write public key file" << std::endl;
        return false;
    }
    
    std::cout << "Public key saved to: " << filename << std::endl;
    return true;
}

std::string SSHGenerator::getPublicKeyString() {
    if (!keyPair) {
        return "";
    }
    
    BIO* bio = BIO_new(BIO_s_mem());
    if (!bio) {
        return "";
    }
    
    if (!PEM_write_bio_PUBKEY(bio, keyPair)) {
        BIO_free(bio);
        return "";
    }
    
    char* publicKeyData;
    long publicKeyLength = BIO_get_mem_data(bio, &publicKeyData);
    
    std::string result(publicKeyData, publicKeyLength);
    
    BIO_free(bio);
    
    return result;
}

std::string SSHGenerator::getPrivateKeyString() {
    if (!keyPair) {
        return "";
    }
    
    BIO* bio = BIO_new(BIO_s_mem());
    if (!bio) {
        return "";
    }
    
    if (!PEM_write_bio_PrivateKey(bio, keyPair, nullptr, nullptr, 0, nullptr, nullptr)) {
        BIO_free(bio);
        return "";
    }
    
    char* privateKeyData;
    long privateKeyLength = BIO_get_mem_data(bio, &privateKeyData);
    
    std::string result(privateKeyData, privateKeyLength);
    
    BIO_free(bio);
    
    return result;
}

bool SSHGenerator::generateRSAKey(int keySize) {
    EVP_PKEY_CTX* ctx = EVP_PKEY_CTX_new_id(EVP_PKEY_RSA, nullptr);
    if (!ctx) {
        return false;
    }
    
    if (EVP_PKEY_keygen_init(ctx) <= 0) {
        EVP_PKEY_CTX_free(ctx);
        return false;
    }
    
    if (EVP_PKEY_CTX_set_rsa_keygen_bits(ctx, keySize) <= 0) {
        EVP_PKEY_CTX_free(ctx);
        return false;
    }
    
    if (EVP_PKEY_keygen(ctx, &keyPair) <= 0) {
        EVP_PKEY_CTX_free(ctx);
        return false;
    }
    
    EVP_PKEY_CTX_free(ctx);
    return true;
}

void SSHGenerator::cleanup() {
    if (keyPair) {
        EVP_PKEY_free(keyPair);
        keyPair = nullptr;
    }
}
