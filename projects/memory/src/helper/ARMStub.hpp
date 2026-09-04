#pragma once

#include <vector>
#include <cstdint>
#include <string>

class ARMStub {
public:
  enum class Architecture {
    ARM32,
    ARM64
  };

  // Constructors
  ARMStub();
  explicit ARMStub(Architecture architecture);

  // Basic functions
  void clear();
  Architecture architecture() const;
  const std::vector<uint8_t>& bytes() const;
  bool empty() const;
  std::string hex() const;

  // Return value setters for different types
  void setVoid();
  void setBool(bool value);
  void setInteger(int32_t value);
  void setUnsignedInteger(uint32_t value);
  void setLong(int64_t value);
  void setUnsignedLong(uint64_t value);
  void setPointer(uintptr_t value);
  void setFloat(float value);
  void setDouble(double value);

private:
  Architecture m_architecture;
  std::vector<uint8_t> m_code;

  // Internal instruction appender
  void append32(std::vector<uint8_t>& code, uint32_t instruction);

  // ARM32 Encoders & Generators
  uint32_t encodeARM32MovW(uint16_t immediate);
  uint32_t encodeARM32MovT(uint16_t immediate);
  void setARM32Integer(uint32_t value);
  void setARM32Long(uint64_t value);

  // ARM64 Encoders & Generators
  uint32_t encodeARM64MovZ32(uint16_t immediate, unsigned shift);
  uint32_t encodeARM64MovK32(uint16_t immediate, unsigned shift);
  uint32_t encodeARM64MovZ64(uint16_t immediate, unsigned shift);
  uint32_t encodeARM64MovK64(uint16_t immediate, unsigned shift);
  void setARM64Integer(uint64_t value, bool is64);
};
