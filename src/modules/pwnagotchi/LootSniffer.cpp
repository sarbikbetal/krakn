#include "LootSniffer.h"

namespace LootSniffer {

HandshakeSniffer &get() {
  static HandshakeSniffer sniffer;
  return sniffer;
}

}  // namespace LootSniffer
