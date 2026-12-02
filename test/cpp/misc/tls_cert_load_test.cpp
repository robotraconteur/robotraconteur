// Regression test for OpenSSLAuthContext::LoadPKCS12FromFile:
// - the server context was stored before the key and certificate were accepted, so a rejected certificate left
//   IsCertificateLoaded() true (TLS handshakes then failed) and a retry threw "Certificate already loaded"
// - a client context created by GetClientCredentials() before the load was kept, so outgoing TLS connections never
//   presented the node certificate

#include <gtest/gtest.h>

#include <boost/filesystem.hpp>
#include <cstdio>
#include <string>

#include <openssl/evp.h>
#include <openssl/pkcs12.h>
#include <openssl/rsa.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>

#include "OpenSSLAuthContext.h"

using RobotRaconteur::detail::OpenSSLAuthContext;

namespace
{
EVP_PKEY* make_rsa_key(int bits)
{
    EVP_PKEY* pkey = NULL;
    EVP_PKEY_CTX* kctx = EVP_PKEY_CTX_new_id(EVP_PKEY_RSA, NULL);
    if (!kctx)
        return NULL;
    if (EVP_PKEY_keygen_init(kctx) <= 0 || EVP_PKEY_CTX_set_rsa_keygen_bits(kctx, bits) <= 0 ||
        EVP_PKEY_keygen(kctx, &pkey) <= 0)
    {
        pkey = NULL;
    }
    EVP_PKEY_CTX_free(kctx);
    return pkey;
}

// Write a self-signed certificate and key with the given RSA size to a PKCS#12 file with an empty password
bool write_p12(const std::string& path, int bits)
{
    EVP_PKEY* pkey = make_rsa_key(bits);
    if (!pkey)
        return false;
    X509* x = X509_new();
    ASN1_INTEGER_set(X509_get_serialNumber(x), 1);
    X509_gmtime_adj(X509_get_notBefore(x), 0);
    X509_gmtime_adj(X509_get_notAfter(x), 3600);
    X509_set_pubkey(x, pkey);
    // A new name rather than X509_get_subject_name, which returns a const name in OpenSSL 4
    X509_NAME* name = X509_NAME_new();
    X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC, reinterpret_cast<const unsigned char*>("tls-load-test"), -1,
                               -1, 0);
    X509_set_subject_name(x, name);
    X509_set_issuer_name(x, name);
    X509_NAME_free(name);
    bool ok = X509_sign(x, pkey, EVP_sha256()) > 0;
    PKCS12* p12 = NULL;
    if (ok)
    {
        p12 = PKCS12_create(const_cast<char*>(""), const_cast<char*>("tls-load-test"), pkey, x, NULL, 0, 0, 0, 0, 0);
        ok = p12 != NULL;
    }
    if (ok)
    {
        FILE* fp = fopen(path.c_str(), "wb");
        ok = fp != NULL && i2d_PKCS12_fp(fp, p12) == 1;
        if (fp)
            fclose(fp);
    }
    if (p12)
        PKCS12_free(p12);
    X509_free(x);
    EVP_PKEY_free(pkey);
    return ok;
}

std::string temp_path(const std::string& name)
{
    return (boost::filesystem::temp_directory_path() / boost::filesystem::unique_path("rr-tls-load-%%%%-%%%%-" + name))
        .string();
}
} // namespace

#if OPENSSL_VERSION_NUMBER >= 0x10100000L
// OpenSSL 1.1.0 and later reject a 512-bit RSA certificate at the default security level
TEST(OpenSSLAuthContext, RejectedCertificateIsNotCommitted)
{
    std::string weak = temp_path("weak.p12");
    std::string good = temp_path("good.p12");
    ASSERT_TRUE(write_p12(weak, 512));
    ASSERT_TRUE(write_p12(good, 2048));

    OpenSSLAuthContext c(RobotRaconteur::NodeID::NewUniqueID());
    EXPECT_ANY_THROW(c.LoadPKCS12FromFile(weak));
    EXPECT_FALSE(c.IsCertificateLoaded());
    EXPECT_ANY_THROW(c.GetServerCredentials());

    // A rejected load can be retried with a usable certificate
    EXPECT_NO_THROW(c.LoadPKCS12FromFile(good));
    EXPECT_TRUE(c.IsCertificateLoaded());

    boost::filesystem::remove(weak);
    boost::filesystem::remove(good);
}
#endif

TEST(OpenSSLAuthContext, ClientContextCreatedBeforeLoadGetsCertificate)
{
    std::string good = temp_path("good.p12");
    ASSERT_TRUE(write_p12(good, 2048));

    OpenSSLAuthContext c(RobotRaconteur::NodeID::NewUniqueID());
    // An outgoing TLS connection made before the node certificate is loaded creates the client context
    boost::shared_ptr<boost::asio::ssl::context> before = c.GetClientCredentials();
    ASSERT_TRUE(before);

    ASSERT_NO_THROW(c.LoadPKCS12FromFile(good));
    boost::shared_ptr<boost::asio::ssl::context> after = c.GetClientCredentials();
    ASSERT_TRUE(after);
    // Connections made after the load present the node certificate
    SSL* ssl = SSL_new(after->native_handle());
    ASSERT_TRUE(ssl != NULL);
    EXPECT_TRUE(SSL_get_certificate(ssl) != NULL);
    SSL_free(ssl);

    boost::filesystem::remove(good);
}
