#include <Shared/Binary.hh>

#include <Helpers/Bits.hh>
#include <Helpers/UTF8.hh>

static constexpr uint32_t PROTOCOL_FLOAT_SCALE = 64;

namespace {
  template<std::signed_integral T>
  constexpr std::make_unsigned_t<T> zigzag(T v) {
      using U = std::make_unsigned_t<T>;
      return (U(v) << 1) ^ U(-int(v < 0));
  }

  template<std::signed_integral T>
  constexpr T unzigzag(std::make_unsigned_t<T> v) {
      using U = std::make_unsigned_t<T>;
      if (v & 1)
          return T(-static_cast<T>(v >> 1) - 1);
      return T(v >> 1);
  }
}
Writer::Writer(uint8_t* v) : at(v), packet(v) {}

void Writer::push(uint8_t val) { *at++ = val; }

template <>
void Writer::Encoder<uint8_t>::write(Writer& w, const uint8_t& val) {
  w.push(val);
}

template <>
void Writer::Encoder<uint16_t>::write(Writer& w, const uint16_t& val) {
  uint16_t v = val;
  while (v > 127) {
    w.write<uint8_t>((v & 127) | 128);
    v >>= 7;
  }
  w.write<uint8_t>(v);
}

template <>
void Writer::Encoder<uint32_t>::write(Writer& w, const uint32_t& val) {
  uint32_t v = val;
  while (v > 127) {
    w.write<uint8_t>((v & 127) | 128);
    v >>= 7;
  }
  w.write<uint8_t>(v);
}

template <>
void Writer::Encoder<uint64_t>::write(Writer& w, const uint64_t& val) {
  uint64_t v = val;
  while (v > 127) {
    w.write<uint8_t>((v & 127) | 128);
    v >>= 7;
  }
  w.write<uint8_t>(v);
}

template <>
void Writer::Encoder<int32_t>::write(Writer& w, const int32_t& val) {
  w.write<uint32_t>(zigzag(val));
}

template <>
void Writer::Encoder<int64_t>::write(Writer& w, const int64_t& val) {
  w.write<uint64_t>(zigzag(val));
}

template <> void Writer::Encoder<float>::write(Writer& w, const float& v) {
  w.write<int64_t>(v * PROTOCOL_FLOAT_SCALE);
}

template <> void Writer::Encoder<double>::write(Writer& w, const double& v) {
  w.write<int64_t>(v * PROTOCOL_FLOAT_SCALE);
}

template <>
void Writer::Encoder<EntityID>::write(Writer& w, const EntityID& id) {
  w.write<EntityID::hash_type>(id.hash);
  if (id.hash)
    w.write<EntityID::id_type>(id.id);
}

template <>
void Writer::Encoder<std::string>::write(Writer& w, const std::string& str) {
  uint32_t len = str.size();
  w.write<uint32_t>(len);
  for (uint32_t i = 0; i < len; ++i)
    w.write<uint8_t>(str[i]);
}

Reader::Reader(const uint8_t* buf) : at(buf), packet(buf) {}

uint8_t Reader::next() { return *at++; }

template <> uint8_t Reader::Decoder<uint8_t>::read(Reader& r) {
  return r.next();
}

template <> uint16_t Reader::Decoder<uint16_t>::read(Reader& r) {
  uint16_t ret = 0;
  for (uint32_t i = 0; i < 3; ++i) {
    uint8_t o = r.read<uint8_t>();
    ret |= ((o & 127) << (i * 7));
    if (o <= 127)
      break;
  }
  return ret;
}

template <> uint32_t Reader::Decoder<uint32_t>::read(Reader& r) {
  uint32_t ret = 0;
  for (uint32_t i = 0; i < 5; ++i) {
    uint8_t o = r.read<uint8_t>();
    ret |= ((o & 127) << (i * 7));
    if (o <= 127)
      break;
  }
  return ret;
}

template <> uint64_t Reader::Decoder<uint64_t>::read(Reader& r) {
  uint64_t ret = 0ll;
  for (uint32_t i = 0; i < 10; ++i) {
    uint8_t o = r.read<uint8_t>();
    ret |= ((o & 127ll) << (i * 7ll));
    if (o <= 127ll)
      break;
  }
  return ret;
}

template <> int32_t Reader::Decoder<int32_t>::read(Reader& r) {
  return unzigzag<int32_t>(r.read<uint32_t>());
}

template <> int64_t Reader::Decoder<int64_t>::read(Reader& r) {
  return unzigzag<int32_t>(r.read<uint64_t>());
}

template <> float Reader::Decoder<float>::read(Reader& r) {
  return r.read<int64_t>() / (float)PROTOCOL_FLOAT_SCALE;
}

template <> double Reader::Decoder<double>::read(Reader& r) {
  return r.read<int64_t>() / (double)PROTOCOL_FLOAT_SCALE;
}

template <> EntityID Reader::Decoder<EntityID>::read(Reader& r) {
  EntityID::hash_type hash = r.read<EntityID::hash_type>();
  EntityID::id_type id = hash ? r.read<EntityID::id_type>() : 0;
  return EntityID(id, hash);
}

template <> void Reader::Decoder<uint8_t>::read(Reader& r, uint8_t& ref) {
  ref = r.read<uint8_t>();
}

template <> void Reader::Decoder<uint16_t>::read(Reader& r, uint16_t& ref) {
  ref = r.read<uint16_t>();
}

template <> void Reader::Decoder<uint32_t>::read(Reader& r, uint32_t& ref) {
  ref = r.read<uint32_t>();
}

template <> void Reader::Decoder<uint64_t>::read(Reader& r, uint64_t& ref) {
  ref = r.read<uint64_t>();
}

template <> void Reader::Decoder<int32_t>::read(Reader& r, int32_t& ref) {
  ref = r.read<int32_t>();
}

template <> void Reader::Decoder<int64_t>::read(Reader& r, int64_t& ref) {
  ref = r.read<int64_t>();
}

template <> void Reader::Decoder<float>::read(Reader& r, float& ref) {
  ref = r.read<float>();
}

template <> void Reader::Decoder<double>::read(Reader& r, double& ref) {
  ref = r.read<double>();
}

template <> void Reader::Decoder<LerpFloat>::read(Reader& r, LerpFloat& ref) {
  ref.set(r.read<float>());
}

template <> void Reader::Decoder<EntityID>::read(Reader& r, EntityID& ref) {
  ref = r.read<EntityID>();
}

template <>
void Reader::Decoder<std::string>::read(Reader& r, std::string& ref) {
  uint32_t len = r.read<uint32_t>();
  ref.clear();
  ref.reserve(len);
  for (uint32_t i = 0; i < len; ++i)
    ref.push_back(r.read<uint8_t>());
}

template <>
void Reader::Decoder<PersistentFlag>::read(Reader& r, PersistentFlag& ref) {
  ref.set(r.read<uint8_t>());
}

Validator::Validator(const uint8_t* start, const uint8_t* end)
    : at(start), end(end) {}

uint8_t Validator::validate_uint8() { return (at += sizeof(uint8_t)) <= end; }

uint8_t Validator::validate_uint32() {
  if (at >= end)
    return 0;
  for (uint8_t i = 0; i < 5; ++i) {
    uint8_t x = *at;
    if (!validate_uint8())
      return 0;
    if (x <= 127)
      return 1;
  }
  return 0;
}

uint8_t Validator::validate_uint64() {
  for (uint8_t i = 0; i < 10; ++i) {
    uint8_t x = *at;
    if (!validate_uint8())
      return 0;
    if (x <= 127)
      return 1;
  }
  return 0;
}

uint8_t Validator::validate_float() { return validate_uint32(); }

uint8_t Validator::validate_string(uint32_t max_len) {
  const uint8_t* old = at;
  if (!validate_uint32())
    return 0;
  Reader reader(old);
  uint32_t byte_len = reader.read<uint32_t>();
#ifdef USE_CODEPOINT_LEN
  if (byte_len == 0)
    return 1;
  if (byte_len + at > end)
    return 0;
  old = at + byte_len;
  UTF8Parser utf8_parser(reinterpret_cast<const char*>(at), byte_len);
  for (uint32_t i = 0; i < max_len; ++i) {
    at += utf8_parser.next_symbol_len();
    if (at < old) {
      utf8_parser.next_symbol();
      continue;
    }
    return (at == old);
  }
  return 0;
#else
  if (byte_len > max_len)
    return 0;
  return (at += byte_len) <= end;
#endif
}
