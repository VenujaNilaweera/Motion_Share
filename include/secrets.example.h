#pragma once
// Copy this file to include/secrets.h and fill it in. Git ignores secrets.h.

#define WIFI_SSID "your-wifi-name"  // must be 2.4 GHz
#define WIFI_PASS "your-wifi-password"

// AWS IoT > Connect > Domain configurations
#define AWS_ENDPOINT "xxxxxxxx-ats.iot.ap-south-1.amazonaws.com"

// Paste the whole xxxxx-certificate.pem.crt file between the brackets
static const char DEVICE_CERT[] = R"PEM(
-----BEGIN CERTIFICATE-----
-----END CERTIFICATE-----
)PEM";

// Paste the whole xxxxx-private.pem.key file between the brackets
static const char DEVICE_KEY[] = R"PEM(
-----BEGIN RSA PRIVATE KEY-----
-----END RSA PRIVATE KEY-----
)PEM";
