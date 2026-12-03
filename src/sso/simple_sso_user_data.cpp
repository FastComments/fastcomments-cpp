#include "fastcomments/sso/simple_sso_user_data.hpp"
#include "fastcomments/sso/helpers.hpp"
#include <sstream>

namespace fastcomments {
namespace sso {

SimpleSSOUserData::SimpleSSOUserData(const std::string& userId,
                                   const std::string& email,
                                   const std::string& avatar,
                                   const std::string& username)
    : userId(userId), email(email), avatar(avatar), username(username) {}

std::string SimpleSSOUserData::toJSON() const {
    std::ostringstream oss;
    oss << "{\n"
        << "    \"avatar\": \"" << escapeJSON(avatar) << "\",\n"
        << "    \"email\": \"" << escapeJSON(email) << "\",\n"
        << "    \"id\": \"" << escapeJSON(userId) << "\"";
    if (!username.empty()) {
        oss << ",\n    \"username\": \"" << escapeJSON(username) << "\"";
    }
    oss << "\n}";
    return oss.str();
}

} // namespace sso
} // namespace fastcomments
