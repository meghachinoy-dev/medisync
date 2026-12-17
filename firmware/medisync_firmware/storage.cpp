#include "storage.h"
#include <EEPROM.h>

// Bump the version if the layout below changes, so old data is ignored.
static const uint32_t STORE_MAGIC = 0x4D530301;   // "MS" + v3.1

struct StoreData {
  uint32_t magic;
  uint8_t  discSide[NUM_COMPARTMENTS];
  uint8_t  count[NUM_COMPARTMENTS];
  uint8_t  checksum;
};

static StoreData store;

static uint8_t calc_checksum(const StoreData& d) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&d);
  uint8_t sum = 0xA5;
  for (size_t i = 0; i < offsetof(StoreData, checksum); i++) sum ^= p[i] + i;
  return sum;
}

static void save() {
  store.checksum = calc_checksum(store);
  EEPROM.put(0, store);
  EEPROM.commit();
}

bool storage_init() {
  EEPROM.begin(sizeof(StoreData) + 8);
  EEPROM.get(0, store);

  bool valid = store.magic == STORE_MAGIC && store.checksum == calc_checksum(store);
  if (valid) {
    for (int i = 0; i < NUM_COMPARTMENTS; i++) {
      if (store.discSide[i] > 1 || store.count[i] > DEFAULT_PILLS_MAX) { valid = false; break; }
    }
  }

  if (!valid) {
    store.magic = STORE_MAGIC;
    for (int i = 0; i < NUM_COMPARTMENTS; i++) {
      store.discSide[i] = 0;                  // assembled on side A
      store.count[i]    = DEFAULT_PILLS_MAX;  // assume freshly filled
    }
    save();
    Serial.println(F("[Store] No saved data — discs on side A, tubes full"));
  } else {
    Serial.println(F("[Store] Disc sides and capsule counts restored from flash"));
  }
  return valid;
}

uint8_t storage_get_disc_side(int tube) {
  if (tube < 1 || tube > NUM_COMPARTMENTS) return 0;
  return store.discSide[tube - 1];
}

void storage_set_disc_side(int tube, uint8_t side) {
  if (tube < 1 || tube > NUM_COMPARTMENTS) return;
  store.discSide[tube - 1] = side ? 1 : 0;
  save();
}

int storage_get_count(int tube) {
  if (tube < 1 || tube > NUM_COMPARTMENTS) return 0;
  return store.count[tube - 1];
}

void storage_set_count(int tube, int count) {
  if (tube < 1 || tube > NUM_COMPARTMENTS) return;
  store.count[tube - 1] = (uint8_t)constrain(count, 0, DEFAULT_PILLS_MAX);
  save();
}
