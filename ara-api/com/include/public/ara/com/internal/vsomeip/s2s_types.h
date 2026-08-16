#ifndef ARA_COM_INTERNAL_SOMEIP_S2S_TYPES_H
#define ARA_COM_INTERNAL_SOMEIP_S2S_TYPES_H

// #include  <map>
// #include <stdint.h>
// #include <string>
// #include <type_traits>
// #include <vector>

enum SerializationTechnologyEnum
{
    SOMEIP,
    SIGNAL_BASED
};

enum DataTypePolicyEnum
{
    LEGACY,
    NETWORK_REPRESENTATION_FROM_COM_SPEC,
    TRANSFORMING_ISIGNAL
};

enum ISignalTypeEnum
{
    ARRAY,
    PRIMITIVE
};

enum ByteOrderEnum
{
    MOST_SIGNIFICANT_BYTE_FIRST,
    MOST_SIGNIFICANT_BYTE_LAST,
    OPAQUE
};

/* class ISignal
{
  public:
    DataTypePolicyEnum dataTypePolicy;
    uint32_t length;
    ISignalTypeEnum iSignalType;
};
class ISignalToIPduMapping
{
  public:
    ByteOrderEnum packingByteOrder;
    uint32_t startPosition;
};
struct IPdu
{
    std::string name;
    uint32_t length;
    std::map<std::string, ISignalToIPduMapping> iSignalToIPduMappings;
};
class S2s
{
};
bool isBig();
uint8_t leftShiftBigEndianArray(std::vector<uint8_t>& array, uint8_t shiftCount, uint8_t fill);
uint8_t leftShiftLittleEndianArray(std::vector<uint8_t>& array, uint8_t shiftCount, uint8_t fill);
uint8_t rightShiftLittleEndianArray(std::vector<uint8_t>& array, uint8_t shiftCount, uint8_t fill);
uint8_t rightShiftBigEndianArray(std::vector<uint8_t>& array, uint8_t shiftCount, uint8_t fill);
template <class T>
typename std::remove_reference<T>::type convert(const std::vector<std::uint8_t>& iSignalData)
{
    std::vector<std::uint8_t> fullData;
    using noRefT = typename std::remove_reference<T>::type;
    if (sizeof(T) > iSignalData.size())
    {
        fullData.resize(sizeof(T));
        if (isBig())
        {
            std::copy(iSignalData.begin(), iSignalData.end(), fullData.begin() + sizeof(T) - iSignalData.size());
        }
        else
        {
            std::copy(iSignalData.begin(), iSignalData.end(), fullData.begin());
        }
        return *reinterpret_cast<const noRefT*>(fullData.data());
    }
    else
    {
        return *reinterpret_cast<const noRefT*>(iSignalData.data());
    }
} */

#endif // ARA_COM_INTERNAL_SOMEIP_S2S_TYPES_H
