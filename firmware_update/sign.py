import os, struct, json, hashlib, sys, binascii
from ecdsa import SigningKey, NIST256p, util


def be_bytes32(x: int):
    return x.to_bytes(32, 'big')

def export_pubkey_raw(vk):
    x = be_bytes32(vk.pubkey.point.x())
    y = be_bytes32(vk.pubkey.point.y())
    return x + y

def load_or_create_key(priv_pem_path="private_key.pem"):
    if os.path.exists(priv_pem_path):
        with open(priv_pem_path, "rb") as f:
            sk = SigningKey.from_pem(f.read())
    else:
        sk = SigningKey.generate(curve=NIST256p)
        with open(priv_pem_path, "wb") as f:
            f.write(sk.to_pem())
        print(f"[i] Generated new ECDSA key -> {priv_pem_path}")
    return sk

def write_pubkey_files(vk, c_header_path="public_key.h"):
    raw = export_pubkey_raw(vk)
    # C header as 64B array (big-endian X||Y)
    as_c = ", ".join(f"0x{b:02X}" for b in raw)
    with open(c_header_path, "w") as f:
        f.write(f"""static const uint8_t FW_PUBKEY_P256[64] = {{ {as_c} }};""")
    print(f"[i] Wrote pubkey -> {c_header_path}")

def sha256_bytes(data: bytes) -> bytes:
    h = hashlib.sha256()
    h.update(data)
    return h.digest()

def main():
    if len(sys.argv) < 2:
        print("Usage: python sign.py <firmware.bin>")
        sys.exit(1)

    fw_path = sys.argv[1]

    with open(fw_path, "rb") as f:
        fw = f.read()

    sk = load_or_create_key()
    vk = sk.get_verifying_key()
    write_pubkey_files(vk)

    fw_hash = sha256_bytes(fw)

    sig = sk.sign_digest_deterministic(
        fw_hash,
        hashfunc=hashlib.sha256,
        sigencode=util.sigencode_string  # surowe r||s
    )
    assert len(sig) == 64

    base, ext = os.path.splitext(fw_path)
    signed_path = f"{base}_signed{ext}"
    with open(signed_path, "wb") as f:
        f.write(fw + sig)

    print("[i] Done.")
    print(f"    hash: {fw_hash.hex()}")

if __name__ == "__main__":
    main()
