#pragma once
#include "mbed.h"
#include "kvstore_global_api.h"
#include "Uids.h"

class UidStore {
public:
    static constexpr size_t kMaxUsers = 10;

    enum class AddResult { Added, AlreadyExists, Full, Error };
    enum class DelResult { Deleted, NotFound, Error };

    bool init()
    {
        // KVStore is expected to be configured by the target / mbed_app.json.
        // If not configured, kv_get/kv_set will fail.
        return load();
    }

    bool load()
    {
        size_t actual = 0;
        int rc = kv_get(kKey, _blob, sizeof(_blob), &actual);
        if (rc == MBED_ERROR_ITEM_NOT_FOUND) {
            // Initialize empty store
            format_empty();
            return persist();
        }
        if (rc != MBED_SUCCESS) return false;
        if (actual != sizeof(_blob)) return false;

        if (!header_ok()) {
            // If corrupted/old, re-init empty
            format_empty();
            return persist();
        }
        return true;
    }

    bool persist()
    {
        int rc = kv_set(kKey, _blob, sizeof(_blob), 0);
        return (rc == MBED_SUCCESS);
    }

    size_t count() const { return _count(); }

    bool contains(const Uid4& uid) const
    {
        for (size_t i = 0; i < kMaxUsers; i++) {
            if (_used(i) && _get(i) == uid) return true;
        }
        return false;
    }

    AddResult add(const Uid4& uid)
    {
        if (contains(uid)) return AddResult::AlreadyExists;

        // find empty slot
        for (size_t i = 0; i < kMaxUsers; i++) {
            if (!_used(i)) {
                _set_used(i, true);
                _set(i, uid);
                return persist() ? AddResult::Added : AddResult::Error;
            }
        }
        return AddResult::Full;
    }

    DelResult remove(const Uid4& uid)
    {
        for (size_t i = 0; i < kMaxUsers; i++) {
            if (_used(i) && _get(i) == uid) {
                _set_used(i, false);
                // Optional: clear bytes
                _set(i, Uid4{});
                return persist() ? DelResult::Deleted : DelResult::Error;
            }
        }
        return DelResult::NotFound;
    }

private:
    // ------- blob format -------
    // [0..3]   magic 'D''O''R''1'
    // [4]      version = 1
    // [5]      reserved
    // [6..7]   used bitmask (10 bits used)
    // [8..]    10 * 4 bytes uids
    static constexpr const char* kKey = "door/users";

    static constexpr uint8_t kMagic[4] = {'D','O','R','1'};
    static constexpr uint8_t kVersion = 1;

    static constexpr size_t kHeaderSize = 8;
    static constexpr size_t kBlobSize = kHeaderSize + kMaxUsers * 4;

    uint8_t _blob[kBlobSize]{};

    void format_empty()
    {
        memset(_blob, 0, sizeof(_blob));
        _blob[0]=kMagic[0]; _blob[1]=kMagic[1]; _blob[2]=kMagic[2]; _blob[3]=kMagic[3];
        _blob[4]=kVersion;
        _blob[6]=0; _blob[7]=0; // used mask
    }

    bool header_ok() const
    {
        return _blob[0]==kMagic[0] && _blob[1]==kMagic[1] && _blob[2]==kMagic[2] && _blob[3]==kMagic[3]
            && _blob[4]==kVersion;
    }

    uint16_t _mask() const { return (uint16_t)_blob[6] | ((uint16_t)_blob[7] << 8); }
    void _set_mask(uint16_t m) { _blob[6] = (uint8_t)(m & 0xFF); _blob[7] = (uint8_t)((m >> 8) & 0xFF); }

    bool _used(size_t idx) const { return (_mask() >> idx) & 0x1; }
    void _set_used(size_t idx, bool used)
    {
        uint16_t m = _mask();
        if (used) m |= (1u << idx);
        else      m &= (uint16_t)~(1u << idx);
        _set_mask(m);
    }

    Uid4 _get(size_t idx) const
    {
        Uid4 u;
        size_t off = kHeaderSize + idx * 4;
        memcpy(u.b, &_blob[off], 4);
        return u;
    }

    void _set(size_t idx, const Uid4& uid)
    {
        size_t off = kHeaderSize + idx * 4;
        memcpy(&_blob[off], uid.b, 4);
    }

    size_t _count() const
    {
        size_t n = 0;
        for (size_t i = 0; i < kMaxUsers; i++) if (_used(i)) n++;
        return n;
    }
};