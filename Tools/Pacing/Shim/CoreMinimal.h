// Just enough of Unreal's basic types to run PacingModel.cpp and PacingSettings.cpp for real, without Unreal.
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#define TEXT(X) X
#define USTRUCT(...)
#define UENUM(...)
#define UCLASS(...)
#define UPROPERTY(...)
#define UMETA(...)
#define GENERATED_BODY()
#define PACINGDIRECTOR_API
using TCHAR = char;
using int32 = int;
using uint8 = unsigned char;
constexpr int32 INDEX_NONE = -1;

struct FName : std::string
{
	FName() = default;
	FName(const char* Text) : std::string(Text) {}
};
using FString = std::string;
struct FVector2D
{
	double X = 0, Y = 0;
	FVector2D(double InX, double InY) : X(InX), Y(InY) {}
};
struct FMath
{
	template <class T> static T Max(T A, T B) { return std::max(A, B); }
	template <class T> static T Min(T A, T B) { return std::min(A, B); }
	template <class T> static T Clamp(T V, T A, T B) { return std::min(std::max(V, A), B); }
	static float Lerp(float A, float B, float T) { return A + (B - A) * T; }
	static float Pow(float A, float B) { return std::pow(A, B); }
};
template <class T> struct TArray : std::vector<T>
{
	using std::vector<T>::vector;
	int32 Num() const { return static_cast<int32>(this->size()); }
	int32 Add(const T& V) { this->push_back(V); return Num() - 1; }
	void Reset() { this->clear(); }
	void RemoveAt(int32 I) { this->erase(this->begin() + I); }
	template <class P> void RemoveAll(P Pred) { this->erase(std::remove_if(this->begin(), this->end(), Pred), this->end()); }
};
template <class K, class V> struct TPair { K Key; V Value; };
template <class K, class V> struct TMap
{
	TArray<TPair<K, V>> Items;
	V* Find(const K& Key) { for (auto& I : Items) { if (I.Key == Key) { return &I.Value; } } return nullptr; }
	const V* Find(const K& Key) const { return const_cast<TMap*>(this)->Find(Key); }
	void Add(const K& Key, const V& Value) { if (V* Known = Find(Key)) { *Known = Value; } else { Items.push_back({ Key, Value }); } }
	void Remove(const K& Key) { Items.RemoveAll([&](const TPair<K, V>& I) { return I.Key == Key; }); }
	void Reset() { Items.clear(); }
	auto begin() const { return Items.begin(); }
	auto end() const { return Items.end(); }
};
