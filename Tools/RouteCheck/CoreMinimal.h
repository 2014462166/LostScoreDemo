// Only on the include path of the standalone route checker.
#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <iterator>
using int32=int32_t;
using uint32=uint32_t;
using uint8=uint8_t;
using TCHAR=char;
#define UE_ARRAY_COUNT(x) int(std::size(x))
#define TEXT(x) x
#define INDEX_NONE -1
namespace FMath { inline auto Abs(int x){return std::abs(x);} inline auto Min(int a,int b){return std::min(a,b);} }
