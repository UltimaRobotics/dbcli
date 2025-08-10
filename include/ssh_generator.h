
#ifndef SSH_GENERATOR_H
#define SSH_GENERATOR_H

#include <string>
#include <openssl/evp.h>
#include <openssl/pem.h>

class SSHGenerator {
public:
    SSHGenerator();
    ~SSHGenerator();
    
    bool generateKeyPair(const std::string& keyName, int keySize = 2048);
    bool savePrivateKey(const std::string& filename, const std::string& passphrase = "");
    bool savePublicKey(const std::string& filename);
    
    std::string getPrivateKeyString();
    std::string getPublicKeyString();

private:
    EVP_PKEY* keyPair;
    
    bool generateRSAKey(int keySize);
    void cleanup();
};

#endif // SSH_GENERATOR_H
