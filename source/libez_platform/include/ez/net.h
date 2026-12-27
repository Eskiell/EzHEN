/* Copyright (C) 2025 LightningMods
 *
 * Shared network helpers (console IPv4 address).
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Minimum size of the output buffer accepted by ez_net_get_ip_address().
 * Matches SCE_NET_CTL_IPV4_ADDR_STR_LEN and leaves room for the
 * EZ_NET_IP_UNKNOWN placeholder.
 */
#define EZ_NET_IP_ADDRESS_SIZE 16

/** Placeholder written when the address cannot be read. */
#define EZ_NET_IP_UNKNOWN "IP NOT FOUND"

typedef enum {
  EZ_NET_IP_OK = 0,
  /** Cable unplugged / no association — the caller may want to retry. */
  EZ_NET_IP_DISCONNECTED,
  /** Net stack not available yet (early boot, rest mode resume). */
  EZ_NET_IP_UNAVAILABLE,
  /** sceNetCtlGetInfo failed for any other reason. */
  EZ_NET_IP_ERROR,
  /** out is NULL or out_size < EZ_NET_IP_ADDRESS_SIZE. */
  EZ_NET_IP_BAD_BUFFER,
} ez_net_ip_status;

/**
 * Read the console IPv4 address as a NUL-terminated string.
 *
 * On every status other than EZ_NET_IP_BAD_BUFFER, `out` is written: either
 * the address or the EZ_NET_IP_UNKNOWN placeholder. Callers that only
 * display the value can therefore ignore the return value, which is what the
 * daemon startup banner and the ShellUI overlay do.
 *
 * @param out       buffer receiving the address; must be non-NULL
 * @param out_size  size of `out`; must be >= EZ_NET_IP_ADDRESS_SIZE
 */
ez_net_ip_status ez_net_get_ip_address(char *out, size_t out_size);

/**
 * True when the console currently has an IPv4 address (cable/Wi-Fi associated).
 * This is the local link check used before starting a download; it does not
 * probe the internet or a specific git host.
 */
bool ez_net_has_ipv4(void);

#ifdef __cplusplus
}
#endif
