#include "card_authorizer.h"

#include <cctype>

namespace thermo {

namespace {

bool equalsIgnoringCase(const char* a, const char* b) {
  while (*a != '\0' && *b != '\0') {
    if (std::toupper(static_cast<unsigned char>(*a)) != std::toupper(static_cast<unsigned char>(*b))) return false;
    ++a;
    ++b;
  }
  return *a == *b;
}

}

const char* CardAuthorizer::holderOf(const char* uid) const {
  if (uid == nullptr || *uid == '\0') return nullptr;
  for (size_t i = 0; i < count_; ++i) {
    if (equalsIgnoringCase(cards_[i].uid, uid)) return cards_[i].holder;
  }
  return nullptr;
}

}
