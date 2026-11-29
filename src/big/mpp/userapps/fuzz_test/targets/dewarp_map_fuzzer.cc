#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include "DewarpMap.h"

namespace {

class Cursor {
 public:
  Cursor(const uint8_t *data, size_t size) : data_(data), size_(size), pos_(0) {}

  uint8_t Byte() {
    if (pos_ >= size_) {
      return 0;
    }
    return data_[pos_++];
  }

  uint32_t U32() {
    uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
      value |= static_cast<uint32_t>(Byte()) << (i * 8);
    }
    return value;
  }

  uint64_t U64() {
    uint64_t value = 0;
    for (int i = 0; i < 8; ++i) {
      value |= static_cast<uint64_t>(Byte()) << (i * 8);
    }
    return value;
  }

  int Range(int min_value, int max_value) {
    const uint32_t span = static_cast<uint32_t>(max_value - min_value + 1);
    return min_value + static_cast<int>(U32() % span);
  }

  float Float(float min_value, float max_value) {
    const double ratio =
        static_cast<double>(U32()) /
        static_cast<double>(std::numeric_limits<uint32_t>::max());
    return static_cast<float>(min_value + (max_value - min_value) * ratio);
  }

  double Double(double min_value, double max_value) {
    const long double ratio =
        static_cast<long double>(U64()) /
        static_cast<long double>(std::numeric_limits<uint64_t>::max());
    return static_cast<double>(min_value + (max_value - min_value) * ratio);
  }

 private:
  const uint8_t *data_;
  size_t size_;
  size_t pos_;
};

int MapWidth(int width_dst, int block_w) {
  return (width_dst % block_w) ? (width_dst / block_w + 2)
                               : (width_dst / block_w + 1);
}

int MapHeight(int height_dst, int block_h) {
  return (height_dst % block_h) ? (height_dst / block_h + 2)
                                : (height_dst / block_h + 1);
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 16 || size > (1U << 16)) {
    return 0;
  }

  Cursor cursor(data, size);

  const int width_src = cursor.Range(1, 512);
  const int height_src = cursor.Range(1, 512);
  const int width_dst = cursor.Range(1, 512);
  const int height_dst = cursor.Range(1, 512);
  const int block_w = cursor.Range(1, 64);
  const int block_h = cursor.Range(1, 64);
  const int bits_map = (cursor.Byte() & 1U) ? 16 : 32;
  const int fractional_bits = cursor.Range(0, 8);
  const int width_map = MapWidth(width_dst, block_w);
  const int height_map = MapHeight(height_dst, block_h);
  const size_t plane_size =
      static_cast<size_t>(width_map) * static_cast<size_t>(height_map);
  const size_t map_words = plane_size * ((bits_map < 17) ? 1U : 2U);

  std::vector<unsigned int> warp_map(map_words);

  double camera_matrix[9];
  double perspective_matrix[9];
  double dist_coeffs[8];

  for (double &value : camera_matrix) {
    value = cursor.Double(-4.0, 4.0);
  }
  for (double &value : perspective_matrix) {
    value = cursor.Double(-4.0, 4.0);
  }
  for (double &value : dist_coeffs) {
    value = cursor.Double(-2.0, 2.0);
  }

  camera_matrix[0] = std::max(0.01, std::abs(camera_matrix[0]));
  camera_matrix[4] = std::max(0.01, std::abs(camera_matrix[4]));
  camera_matrix[8] = std::max(0.01, std::abs(camera_matrix[8]));
  perspective_matrix[8] =
      std::max(0.01, std::abs(perspective_matrix[8]));

  const float fov_ratio = cursor.Float(0.01f, 2.0f);
  const float scale_fx = cursor.Float(0.1f, 4.0f);
  const float scale_fy = cursor.Float(0.1f, 4.0f);
  const float shift_x = cursor.Float(-128.0f, 128.0f);
  const float shift_y = cursor.Float(-128.0f, 128.0f);

  double computed_scale = 1.0;
  int offset_x = 0;
  int offset_y = 0;
  computePerspectiveFront(perspective_matrix, width_dst, height_dst,
                          &computed_scale, &offset_x, &offset_y);

  CreateUpdatePerspectiveMap(warp_map.data(), width_map, height_map, bits_map,
                             fractional_bits, perspective_matrix, width_dst,
                             height_dst, block_w, block_h, scale_fx, scale_fy,
                             shift_x, shift_y);

  CreateUpdateDewarpMap(warp_map.data(), width_map, height_map, bits_map,
                        fractional_bits, camera_matrix, dist_coeffs, width_src,
                        height_src, fov_ratio, block_w, block_h);

  CreateUpdateFisheyeDewarpMap(warp_map.data(), width_map, height_map,
                               bits_map, fractional_bits, camera_matrix,
                               dist_coeffs, width_src, height_src, fov_ratio,
                               block_w, block_h);

  CreateUpdateFisheyeExpandMap(
      warp_map.data(), width_map, height_map, bits_map, fractional_bits,
      width_src, height_src, width_dst, height_dst,
      cursor.Float(-64.0f, static_cast<float>(width_src + 64)),
      cursor.Float(-64.0f, static_cast<float>(height_src + 64)),
      cursor.Double(1.0, static_cast<double>(std::max(width_src, height_src))),
      block_w, block_h);

  CreateUpdateWarpPolarMap(
      warp_map.data(), width_map, height_map, bits_map, fractional_bits,
      width_src, height_src, width_dst, height_dst,
      cursor.Float(-64.0f, static_cast<float>(width_src + 64)),
      cursor.Float(-64.0f, static_cast<float>(height_src + 64)),
      cursor.Double(1.0, static_cast<double>(std::max(width_src, height_src))),
      cursor.Range(0, height_dst), cursor.Range(0, width_dst),
      cursor.Range(0, width_dst), block_w, block_h, cursor.Range(0, 63),
      cursor.Double(-180.0, 180.0), cursor.Double(-180.0, 180.0),
      cursor.Double(-180.0, 180.0), cursor.Double(-180.0, 180.0),
      cursor.Double(1.0, 360.0), cursor.Double(1.0, 360.0),
      cursor.Double(1.0, 360.0), cursor.Double(1.0, 360.0),
      cursor.Range(0, 1), cursor.Double(-0.5, 1.2), cursor.Double(-0.5, 1.2),
      cursor.Double(-0.5, 1.2), cursor.Double(-0.5, 1.2),
      cursor.Double(-0.5, 1.2), cursor.Double(-0.5, 1.2),
      cursor.Double(-0.5, 1.2), cursor.Double(-0.5, 1.2));

  return 0;
}
