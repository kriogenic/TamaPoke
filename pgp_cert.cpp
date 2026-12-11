// Port of pgpemu's pgp_cert.c (BSD licence, see CREDITS.md). Same algorithm;
// the device key and blob are parameters instead of globals.
#include "pgp_cert.h"

#include <string.h>

#ifdef PGP_HOST_TEST
#include <stdlib.h>
#include "tiny_aes.h"
static_assert(sizeof(AES_ctx) <= sizeof(PgpAes::ctx), "PgpAes too small for tiny-AES");

void pgpAesSetKey(PgpAes *a, const uint8_t key[16]) { AES_init_ctx((AES_ctx *)a->ctx, key); }
void pgpAesEncrypt(PgpAes *a, const uint8_t in[16], uint8_t out[16]) {
  memcpy(out, in, 16);
  AES_ECB_encrypt((AES_ctx *)a->ctx, out);
}
void pgpAesFree(PgpAes *a) { memset(a, 0, sizeof(*a)); }
void pgpRandomFill(uint8_t *buf, size_t len) {
  for (size_t i = 0; i < len; i++) buf[i] = (uint8_t)(rand() & 0xff);
}
#else
#include <aes/esp_aes.h>
#include <esp_random.h>
static_assert(sizeof(esp_aes_context) <= sizeof(PgpAes::ctx), "PgpAes too small for esp_aes");

void pgpAesSetKey(PgpAes *a, const uint8_t key[16]) {
  esp_aes_init((esp_aes_context *)a->ctx);
  esp_aes_setkey((esp_aes_context *)a->ctx, key, 128);
}
void pgpAesEncrypt(PgpAes *a, const uint8_t in[16], uint8_t out[16]) {
  esp_aes_crypt_ecb((esp_aes_context *)a->ctx, ESP_AES_ENCRYPT, in, out);
}
void pgpAesFree(PgpAes *a) { esp_aes_free((esp_aes_context *)a->ctx); }
void pgpRandomFill(uint8_t *buf, size_t len) { esp_fill_random(buf, len); }
#endif

// flash data the real device sends; all zero works
static const uint8_t FLASH_DATA[10] = {0};

static void initNonceHash(const uint8_t *nonce, int datalen, uint8_t out[16]) {
  memcpy(out + 1, nonce, 13);
  out[0] = 57;
  out[14] = (datalen >> 8) & 0xff;
  out[15] = datalen & 0xff;
}

static void initNonceCtr(const uint8_t *nonce, uint8_t out[16]) {
  memcpy(out + 1, nonce, 13);
  out[0] = 1;
  out[14] = 0;
  out[15] = 0;
}

static void incCtr(uint8_t ctr[16]) {
  ctr[15]++;
  if (ctr[15] == 0) ctr[14]++;
}

void pgpAesHash(PgpAes *a, const uint8_t *nonce, const uint8_t *data, int count, uint8_t out[16]) {
  uint8_t tmp[16], tmp2[16], nh[16];
  initNonceHash(nonce, count, nh);
  pgpAesEncrypt(a, nh, tmp);
  for (int b = 0; b < count / 16; b++) {
    for (int j = 0; j < 16; j++) tmp[j] ^= data[b * 16 + j];
    memcpy(tmp2, tmp, 16);
    pgpAesEncrypt(a, tmp2, tmp);
  }
  memcpy(out, tmp, 16);
}

void pgpEncryptBlock(PgpAes *a, const uint8_t iv[16], const uint8_t *nonce, uint8_t out[16]) {
  uint8_t ctr[16], tmp[16];
  initNonceCtr(nonce, ctr);
  pgpAesEncrypt(a, ctr, tmp);
  for (int i = 0; i < 16; i++) out[i] = tmp[i] ^ iv[i];
}

void pgpAesCtr(PgpAes *a, const uint8_t *nonce, const uint8_t *data, int count, uint8_t *out) {
  uint8_t ctr[16], ectr[16];
  initNonceCtr(nonce, ctr);
  for (int b = 0; b < count / 16; b++) {
    incCtr(ctr);
    pgpAesEncrypt(a, ctr, ectr);
    for (int j = 0; j < 16; j++) out[b * 16 + j] = ectr[j] ^ data[b * 16 + j];
  }
}

void pgpGenChal0(const uint8_t mac[6], const uint8_t deviceKey[16], const uint8_t blob[256],
                 const uint8_t challenge[16], const uint8_t mainNonce[16],
                 const uint8_t mainKey[16], const uint8_t outerNonce[16],
                 PgpChallengeData *out) {
  uint8_t revmac[6], hash[16];
  for (int i = 0; i < 6; i++) revmac[i] = mac[5 - i];

  PgpMainChallenge main;
  memcpy(main.bt_addr, revmac, 6);
  memcpy(main.key, mainKey, 16);
  memcpy(main.nonce, mainNonce, 16);
  memcpy(main.flash_data, FLASH_DATA, 10);

  PgpAes a;
  pgpAesSetKey(&a, mainKey);
  pgpAesCtr(&a, main.nonce, challenge, 16, main.encrypted_challenge);
  pgpAesHash(&a, main.nonce, challenge, 16, hash);
  pgpEncryptBlock(&a, hash, main.nonce, main.encrypted_hash);
  pgpAesFree(&a);

  memset(out->state, 0, 4);
  memcpy(out->nonce, outerNonce, 16);
  memcpy(out->bt_addr, revmac, 6);
  memcpy(out->blob, blob, 256);

  pgpAesSetKey(&a, deviceKey);
  pgpAesHash(&a, out->nonce, (const uint8_t *)&main, 80, hash);
  pgpEncryptBlock(&a, hash, out->nonce, out->encrypted_hash);
  pgpAesCtr(&a, out->nonce, (const uint8_t *)&main, 80, out->encrypted_main_challenge);
  pgpAesFree(&a);
}

void pgpGenNextChal(const uint8_t *data, const uint8_t key[16], const uint8_t nonce[16],
                    PgpNextChallenge *out) {
  uint8_t block[16], hash[16];
  if (data) {
    memcpy(block, data, 16);
  } else {
    memset(block, 0, 16);
    block[0] = 0xaa;
  }
  memcpy(out->nonce, nonce, 16);

  PgpAes a;
  pgpAesSetKey(&a, key);
  pgpAesCtr(&a, out->nonce, block, 16, out->encrypted_challenge);
  pgpAesHash(&a, out->nonce, block, 16, hash);
  pgpEncryptBlock(&a, hash, out->nonce, out->encrypted_hash);
  pgpAesFree(&a);
}

bool pgpDecryptNext(const uint8_t *data, const uint8_t key[16], uint8_t out[16]) {
  PgpNextChallenge chal;
  memcpy(&chal, data, sizeof(chal));

  PgpAes a;
  pgpAesSetKey(&a, key);
  pgpAesCtr(&a, chal.nonce, chal.encrypted_challenge, 16, out);

  uint8_t encNonce[16], hash[16];
  pgpEncryptBlock(&a, chal.encrypted_hash, chal.nonce, encNonce);
  pgpAesHash(&a, chal.nonce, out, 16, hash);
  pgpAesFree(&a);
  return memcmp(hash, encNonce, 16) == 0;
}

void pgpReconnectResponse(const uint8_t key[16], const uint8_t challenge[32], uint8_t out[16]) {
  PgpAes a;
  pgpAesSetKey(&a, key);
  pgpAesEncrypt(&a, challenge, out);
  pgpAesFree(&a);
  for (int i = 0; i < 16; i++) out[i] ^= challenge[i + 16];
}
