#include <gtest/gtest.h>
#include "fastcomments/sso/helpers.hpp"
#include "fastcomments/sso/secure_sso_user_data.hpp"
#include "fastcomments/sso/simple_sso_user_data.hpp"
#include "fastcomments/sso/secure_sso_payload.hpp"
#include "fastcomments/sso/fastcomments_sso.hpp"
#include <chrono>
#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/buffer.h>

using namespace fastcomments::sso;

const std::string API_KEY = "test-api-key-12345";
const std::string USER_ID = "test-user-123";
const std::string EMAIL = "test@example.com";
const std::string USERNAME = "testuser";
const std::string AVATAR = "https://example.com/avatar.jpg";

std::string base64Decode(const std::string& encoded) {
    BIO* b64 = BIO_new(BIO_f_base64());
    BIO* bmem = BIO_new_mem_buf(encoded.c_str(), encoded.length());
    bmem = BIO_push(b64, bmem);
    BIO_set_flags(bmem, BIO_FLAGS_BASE64_NO_NL);

    char buffer[1024];
    int length = BIO_read(bmem, buffer, 1024);
    BIO_free_all(bmem);

    return std::string(buffer, length);
}

TEST(HelpersTest, CreateVerificationHash) {
    auto now = std::chrono::system_clock::now();
    int64_t timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()
    ).count();
    std::string userData = "test_data_base64";

    std::string result = createVerificationHash(API_KEY, timestamp, userData);

    EXPECT_FALSE(result.empty());
    EXPECT_EQ(result.length(), 64);
}

TEST(SecureSSOUserDataTest, CreateUserData) {
    SecureSSOUserData user(USER_ID, EMAIL, USERNAME, AVATAR);

    EXPECT_EQ(user.userId, USER_ID);
    EXPECT_EQ(user.email, EMAIL);
    EXPECT_EQ(user.username, USERNAME);
    EXPECT_EQ(user.avatar, AVATAR);
}

TEST(SimpleSSOUserDataTest, CreateUserData) {
    SimpleSSOUserData user(USER_ID, EMAIL, AVATAR);

    EXPECT_EQ(user.userId, USER_ID);
    EXPECT_EQ(user.email, EMAIL);
    EXPECT_EQ(user.avatar, AVATAR);
}

TEST(FastCommentsSSOTest, CreateSecureSSO) {
    SecureSSOUserData user(USER_ID, EMAIL, USERNAME, AVATAR);
    FastCommentsSSO sso = FastCommentsSSO::newSecure(API_KEY, user);

    std::string token = sso.createToken();
    EXPECT_FALSE(token.empty());
}

int64_t nowMillis() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
}

TEST(FastCommentsSSOTest, CreateSecureSSOTimestampIsMilliseconds) {
    SecureSSOUserData user(USER_ID, EMAIL, USERNAME, AVATAR);

    int64_t before = nowMillis();
    std::string token = FastCommentsSSO::newSecure(API_KEY, user).createToken();
    int64_t after = nowMillis();

    const std::string key = "\"timestamp\": ";
    size_t pos = token.find(key);
    ASSERT_NE(pos, std::string::npos);
    int64_t timestamp = std::stoll(token.substr(pos + key.length()));

    EXPECT_GE(timestamp, before);
    EXPECT_LE(timestamp, after);

    std::string expectedHash = createVerificationHash(API_KEY, timestamp, user.asJsonBase64());
    EXPECT_NE(token.find(expectedHash), std::string::npos);
}

TEST(FastCommentsSSOTest, CreateSimpleSSO) {
    SimpleSSOUserData user(USER_ID, EMAIL, AVATAR);
    FastCommentsSSO sso = FastCommentsSSO::newSimple(user);

    std::string token = sso.createToken();
    EXPECT_FALSE(token.empty());
}

TEST(FastCommentsSSOTest, SecureSSOUsesWireFormatKeys) {
    SecureSSOUserData user(USER_ID, EMAIL, USERNAME, AVATAR);
    std::string token = FastCommentsSSO::newSecure(API_KEY, user).createToken();

    EXPECT_NE(token.find("\"userDataJSONBase64\": \"" + user.asJsonBase64() + "\""), std::string::npos);
    EXPECT_NE(token.find("\"verificationHash\": \""), std::string::npos);

    EXPECT_EQ(base64Decode(user.asJsonBase64()),
        "{\n"
        "    \"avatar\": \"" + AVATAR + "\",\n"
        "    \"email\": \"" + EMAIL + "\",\n"
        "    \"id\": \"" + USER_ID + "\",\n"
        "    \"username\": \"" + USERNAME + "\"\n"
        "}");
}

TEST(FastCommentsSSOTest, SimpleSSOIsWrapped) {
    SimpleSSOUserData user(USER_ID, EMAIL, AVATAR);

    EXPECT_EQ(user.toJSON(),
        "{\n"
        "    \"avatar\": \"" + AVATAR + "\",\n"
        "    \"email\": \"" + EMAIL + "\",\n"
        "    \"id\": \"" + USER_ID + "\"\n"
        "}");
    EXPECT_EQ(FastCommentsSSO::newSimple(user).createToken(),
        "{\"simpleSSOUser\": " + user.toJSON() + "}");
}

TEST(FastCommentsSSOTest, SimpleSSOSendsUsernameWhenSet) {
    SimpleSSOUserData user(USER_ID, EMAIL, AVATAR, USERNAME);
    std::string token = FastCommentsSSO::newSimple(user).createToken();

    EXPECT_NE(token.find("\"username\": \"" + USERNAME + "\""), std::string::npos);
}

TEST(FastCommentsSSOTest, UserDataIsJSONEscaped) {
    const std::string hostile = "x\",\"isAdmin\":true,\"a\":\"\\\n\t\x01";
    const std::string escaped = "x\\\",\\\"isAdmin\\\":true,\\\"a\\\":\\\"\\\\\\u000a\\u0009\\u0001";

    std::string secure = SecureSSOUserData(USER_ID, EMAIL, hostile, AVATAR).toJSON();
    EXPECT_NE(secure.find("\"username\": \"" + escaped + "\"\n"), std::string::npos) << secure;

    std::string simple = SimpleSSOUserData(USER_ID, EMAIL, AVATAR, hostile).toJSON();
    EXPECT_NE(simple.find("\"username\": \"" + escaped + "\"\n"), std::string::npos) << simple;
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
