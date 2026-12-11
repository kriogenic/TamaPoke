// Pokemon GO Plus certificate crypto: AES-CTR plus an AES-CBC-MAC style hash,
// ported from pgpemu (Yohanes Nugroho, spezifisch; BSD licence, see CREDITS.md).
// No hardware here except AES-ECB, which is hardware AES on the board and
// tiny-AES in the host tests (PGP_HOST_TEST).
#pragma once
#include <stddef.h>
#include <stdint.h>

#define PGP_KEY_LEN 16
#define PGP_BLOB_LEN 256
#define PGP_CHAL0_LEN 378  // sizeof(PgpChallengeData)
#define PGP_NEXT_LEN 52    // sizeof(PgpNextChallenge)

struct PgpMainChallenge {
  uint8_t bt_addr[6];
  uint8_t key[16];
  uint8_t nonce[16];
  uint8_t encrypted_challenge[16];
  uint8_t encrypted_hash[16];
  uint8_t flash_data[10];
} __attribute__((packed));

struct PgpChallengeData {
  uint8_t state[4];
  uint8_t nonce[16];
  uint8_t encrypted_main_challenge[80];
  uint8_t encrypted_hash[16];
  uint8_t bt_addr[6];
  uint8_t blob[256];
} __attribute__((packed));

struct PgpNextChallenge {
  uint8_t state[4];
  uint8_t nonce[16];
  uint8_t encrypted_challenge[16];
  uint8_t encrypted_hash[16];
} __attribute__((packed));

static_assert(sizeof(PgpMainChallenge) == 80, "main challenge is 80 bytes");
static_assert(sizeof(PgpChallengeData) == PGP_CHAL0_LEN, "challenge 0 is 378 bytes");
static_assert(sizeof(PgpNextChallenge) == PGP_NEXT_LEN, "next challenge is 52 bytes");

// one AES-128 key schedule; opaque storage big enough for both back ends
struct PgpAes {
  alignas(8) uint8_t ctx[256];
};

void pgpAesSetKey(PgpAes *a, const uint8_t key[16]);
void pgpAesEncrypt(PgpAes *a, const uint8_t in[16], uint8_t out[16]);
void pgpAesFree(PgpAes *a);

// random bytes (esp_fill_random on the board, rand() in the host tests)
void pgpRandomFill(uint8_t *buf, size_t len);

void pgpAesHash(PgpAes *a, const uint8_t *nonce, const uint8_t *data, int count, uint8_t out[16]);
void pgpAesCtr(PgpAes *a, const uint8_t *nonce, const uint8_t *data, int count, uint8_t *out);
void pgpEncryptBlock(PgpAes *a, const uint8_t iv[16], const uint8_t *nonce, uint8_t out[16]);

// first challenge sent to the app; mac is the clone's BT address (not reversed)
void pgpGenChal0(const uint8_t mac[6], const uint8_t deviceKey[16], const uint8_t blob[256],
                 const uint8_t challenge[16], const uint8_t mainNonce[16],
                 const uint8_t mainKey[16], const uint8_t outerNonce[16],
                 PgpChallengeData *out);

// data == nullptr sends the fixed {0xaa, 0, ...} block like the real device
void pgpGenNextChal(const uint8_t *data, const uint8_t key[16], const uint8_t nonce[16],
                    PgpNextChallenge *out);

// decrypts a PgpNextChallenge from the app into out[16]; true if its hash checks out
bool pgpDecryptNext(const uint8_t *data, const uint8_t key[16], uint8_t out[16]);

void pgpReconnectResponse(const uint8_t key[16], const uint8_t challenge[32], uint8_t out[16]);
