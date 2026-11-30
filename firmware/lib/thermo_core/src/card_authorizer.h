#pragma once

#include <cstddef>

namespace thermo {

struct AuthorizedCard {
  const char* uid;
  const char* holder;
};

class CardAuthorizer {
 public:
  CardAuthorizer(const AuthorizedCard* cards, size_t count) : cards_(cards), count_(count) {}

  const char* holderOf(const char* uid) const;

 private:
  const AuthorizedCard* cards_;
  size_t count_;
};

}
