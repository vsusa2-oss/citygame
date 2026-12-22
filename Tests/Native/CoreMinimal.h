#pragma once
// Just enough of Unreal's types to compile Source/CityGame/CityRules.* without the engine.
#include <cstdint>
#include <map>
#include <string>

using int32 = std::int32_t;
using int64 = std::int64_t;
using uint8 = std::uint8_t;
using FText = std::string;

struct FName
{
	std::string Value;
	FName() = default;
	FName(const char* In) : Value(In) {}
	bool IsNone() const { return Value.empty(); }
	bool operator==(const FName& Other) const { return Value == Other.Value; }
	bool operator<(const FName& Other) const { return Value < Other.Value; }
};

template <typename K, typename V>
struct TMap
{
	std::map<K, V> Data;
	const V* Find(const K& Key) const { auto It = Data.find(Key); return It == Data.end() ? nullptr : &It->second; }
	void Add(const K& Key, const V& Value) { Data[Key] = Value; }
	void Remove(const K& Key) { Data.erase(Key); }
	int32 Num() const { return static_cast<int32>(Data.size()); }
};

#define USTRUCT(...)
#define UENUM(...)
#define UPROPERTY(...)
#define GENERATED_BODY()
