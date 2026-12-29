// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
// Self-signed certificate for https://192.168.4.1, so a phone on the hotspot can use the browser's
// location feature (browsers only allow it on https pages). Phones will show a security warning once.
//
// NOTE: this key is public (it ships in every firmware build), so it gives encryption but no proof of
// identity. Do not reuse it for anything else. To make a new pair, for example:
//   openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:prime256v1 -nodes -days 36500 \
//     -subj "/CN=PrepperCache Pocket" -addext "subjectAltName=IP:192.168.4.1,DNS:preppercache.pocket" -keyout key.pem -out cert.pem
#pragma once

static const char HTTPS_CERT[] = R"PEM(-----BEGIN CERTIFICATE-----
MIIBlzCCAT6gAwIBAgIUban45JddL4rjkljtX0Kw+qwGCp8wCgYIKoZIzj0EAwIw
HjEcMBoGA1UEAwwTUHJlcHBlckNhY2hlIFBvY2tldDAgFw0yNjEyMjgyMzE4NTFa
GA8yMTI2MTIwNDIzMTg1MVowHjEcMBoGA1UEAwwTUHJlcHBlckNhY2hlIFBvY2tl
dDBZMBMGByqGSM49AgEGCCqGSM49AwEHA0IABNGX2BmRePuu5E1eTNApvkJ2DINe
9uR14ukIiNezM+yrZA+rJ9ox4jxL4vq5BOfnHaTV70aaS/OKCrDBzcz72w2jWDBW
MB0GA1UdDgQWBBS0Uc8z/6V98VQj90VJ9kd6684lhDAPBgNVHRMBAf8EBTADAQH/
MCQGA1UdEQQdMBuHBMCoBAGCE3ByZXBwZXJjYWNoZS5wb2NrZXQwCgYIKoZIzj0E
AwIDRwAwRAIgDmvBbYEMbJD5f3EzJWDCMZQHbG5WwgvMLAJ6dNUP3nACIFawFOkS
jNT8fkiwDgc3IoCiNGSrTaIvy36gOO365/jr
-----END CERTIFICATE-----
)PEM";

static const char HTTPS_KEY[] = R"PEM(-----BEGIN PRIVATE KEY-----
MIGHAgEAMBMGByqGSM49AgEGCCqGSM49AwEHBG0wawIBAQQgLaXJrXFCM2sr97ZB
0mIAjRtm9dUmuMho0rCY09WDi8ihRANCAATRl9gZkXj7ruRNXkzQKb5CdgyDXvbk
deLpCIjXszPsq2QPqyfaMeI8S+L6uQTn5x2k1e9Gmkvzigqwwc3M+9sN
-----END PRIVATE KEY-----
)PEM";
