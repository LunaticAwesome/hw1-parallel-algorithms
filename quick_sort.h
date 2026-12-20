#pragma once
#include <cstddef>
#include <utility>
#include <algorithm>
#include <parlay/random.h>
#include <parlay/parallel.h>
#include <parlay/sequence.h>

template<bool PARALLEL, size_t PAR_THRESHOLD, typename T, size_t PIVOT_RETRIES = 4>
void quick_sort_impl(T* arr, size_t lo, size_t hi, parlay::random_generator gen)
{
  if (hi - lo <= 1)
  {
    return;
  }

  const size_t n = hi - lo;
  size_t lt = lo;
  size_t gt = hi;
  size_t attempt = 0;

  #pragma unroll
  do
  {
    const size_t ind = gen() % n;
    const T pivot = arr[lo + ind];

    lt = lo;
    size_t i = lo;
    gt = hi;

    while (i < gt)
    {
      if (arr[i] < pivot)
      {
        std::swap(arr[lt], arr[i]);
        ++lt;
        ++i;
      }
      else if (arr[i] > pivot)
      {
        --gt;
        std::swap(arr[i], arr[gt]);
      }
      else
      {
        ++i;
      }
    }

    const size_t left_size  = lt - lo;
    const size_t right_size = hi - gt;
    const size_t min_size   = std::min(left_size, right_size);

    if (min_size >= n / PIVOT_RETRIES || n <= 100)
    {
      break;
    }
  } while (++attempt < PIVOT_RETRIES);

  const size_t left_lo  = lo;
  const size_t left_hi  = lt;
  const size_t right_lo = gt;
  const size_t right_hi = hi;

  if constexpr (PARALLEL)
  {
    if (n > PAR_THRESHOLD)
    {
      parlay::par_do(
        [&]() { quick_sort_impl<PARALLEL, PAR_THRESHOLD, T, PIVOT_RETRIES>(arr, left_lo,  left_hi,  gen[left_lo]);  },
        [&]() { quick_sort_impl<PARALLEL, PAR_THRESHOLD, T, PIVOT_RETRIES>(arr, right_lo, right_hi, gen[right_hi]); }
      );
    }
    else
    {
      quick_sort_impl<PARALLEL, PAR_THRESHOLD, T, PIVOT_RETRIES>(arr, left_lo,  left_hi,  gen);
      quick_sort_impl<PARALLEL, PAR_THRESHOLD, T, PIVOT_RETRIES>(arr, right_lo, right_hi, gen);
    }
  }
  else
  {
    quick_sort_impl<PARALLEL, PAR_THRESHOLD, T, PIVOT_RETRIES>(arr, left_lo,  left_hi,  gen);
    quick_sort_impl<PARALLEL, PAR_THRESHOLD, T, PIVOT_RETRIES>(arr, right_lo, right_hi, gen);
  }
}

template<typename T>
void quick_sort_seq(parlay::sequence<T>& arr)
{
  auto gen = parlay::random_generator();
  quick_sort_impl<false, 100'000, T>(arr.data(), 0, arr.size(), gen);
}

template<typename T>
void quick_sort_par(parlay::sequence<T>& arr)
{
  auto gen = parlay::random_generator();
  quick_sort_impl<true, 100'000, T>(arr.data(), 0, arr.size(), gen);
}