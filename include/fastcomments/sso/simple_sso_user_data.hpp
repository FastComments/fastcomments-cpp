#ifndef FASTCOMMENTS_SSO_SIMPLE_SSO_USER_DATA_HPP
#define FASTCOMMENTS_SSO_SIMPLE_SSO_USER_DATA_HPP

#include <string>

namespace fastcomments {
namespace sso {

class SimpleSSOUserData {
public:
    std::string userId;
    std::string email;
    std::string avatar;
    // The server requires a username to authenticate the user.
    std::string username;

    SimpleSSOUserData(const std::string& userId,
                     const std::string& email,
                     const std::string& avatar,
                     const std::string& username = "");

    std::string toJSON() const;
};

} // namespace sso
} // namespace fastcomments

#endif // FASTCOMMENTS_SSO_SIMPLE_SSO_USER_DATA_HPP
