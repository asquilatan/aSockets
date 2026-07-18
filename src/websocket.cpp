#include "websocket.h"
#include <openssl/sha.h>
#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/buffer.h>

namespace crypto {

std::vector<uint8_t> sha1(const std::string& input) {
    std::vector<uint8_t> digest(SHA_DIGEST_LENGTH);
    SHA1(reinterpret_cast<const unsigned char*>(input.data()), input.size(), digest.data());
    return digest;
}

std::string base64_encode(const std::vector<uint8_t>& data) {
    BIO *b64 = BIO_new(BIO_f_base64());
    BIO *bio = BIO_new(BIO_s_mem());
    bio = BIO_push(b64, bio);

    // Disable default newlines in the Base64 output
    BIO_set_flags(bio, BIO_FLAGS_BASE64_NO_NL);
    
    BIO_write(bio, data.data(), static_cast<int>(data.size()));
    BIO_flush(bio);

    BUF_MEM *bufferPtr;
    BIO_get_mem_ptr(bio, &bufferPtr);

    std::string result(bufferPtr->data, bufferPtr->length);
    BIO_free_all(bio);

    return result;
}

} // namespace crypto

namespace websocket {

std::string calculate_accept_key(const std::string& client_key) {
    std::string magic = client_key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    std::vector<uint8_t> hash = crypto::sha1(magic);
    return crypto::base64_encode(hash);
}

} // namespace websocket
