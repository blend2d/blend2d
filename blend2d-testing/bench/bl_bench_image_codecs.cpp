#include <blend2d/blend2d.h>

#include <blend2d-testing/commons/zero_bench.h>
#include <blend2d-testing/resources/abeezee_regular_ttf.h>

#include <algorithm>
#include <initializer_list>
#include <optional>
#include <vector>

namespace bl::Benchmarks {

static bool walk_directory(BLString path, auto cb) noexcept {
  constexpr size_t kBulkRemove = 128;

  size_t path_base_size = path.size();
  size_t pending_index = 0u;
  BLArray<BLString> pending_entries;
  BLString entry_prefix;

  for (;;) {
    BLDirectoryIterator dir_iterator;
    BLResult result = dir_iterator.open(path.data());

    if (result != BL_SUCCESS) {
      printf("Failed to open directory %s: %s\n", path.data(), bl_result_as_string(result));
      return false;
    }

    BLStringView entry_name;
    BLFileInfo entry_info;

    while (dir_iterator.next(&entry_name, &entry_info) == BL_SUCCESS) {
      BLString entry_path(entry_prefix);
      if (!entry_path.is_empty()) {
        entry_path.append('/');
      }
      entry_path.append(entry_name);

      BLString full_path(path);
      full_path.append('/');
      full_path.append(entry_name);

      if (entry_info.is_regular()) {
        cb(full_path, entry_path);
      }
      else if (entry_info.is_directory()) {
        pending_entries.append(entry_path);
      }
    }

    if (pending_index >= pending_entries.size()) {
      break;
    }

    entry_prefix = pending_entries[pending_index];
    path.truncate(path_base_size);
    path.append('/');
    path.append(entry_prefix);

    if (++pending_index == kBulkRemove) {
      pending_index = 0;
      pending_entries.remove(0, kBulkRemove);
    }
  }
  return true;
};

static void stringify_image_info(ZeroBench::String& sb, const BLImageInfo& info) noexcept {
  sb.append_format("%s", info.compression);
}

static void stringify_pixel_format(ZeroBench::String& sb, BLFormat format) noexcept {
  switch (format) {
    case BL_FORMAT_PRGB32:
      sb.append("PRGB32");
      break;

    case BL_FORMAT_XRGB32:
      sb.append("XRGB32");
      break;

    case BL_FORMAT_A8:
      sb.append("A8");
      break;

    default:
      sb.append("?");
      break;
  }
}

#define FAIL_ON_ERROR(...) do {                    \
  BLResult _result = __VA_ARGS__;                  \
  if (_result != BL_SUCCESS) {                     \
    ctx.make_failed(bl_result_as_string(_result)); \
    return;                                        \
  }                                                \
} while(0)

class ImageDecoderBenchmark : public ZeroBench::Benchmark {
public:
  BLString _image_path;
  BLImageCodec _image_codec;
  BLArray<uint8_t> _image_data;

  ImageDecoderBenchmark(BLStringView name, BLStringView path) : ZeroBench::Benchmark() {
    set_label(0u, name.data(), name.size());
    _image_path.assign(path);
  }

  void prepare(ZeroBench::Context& ctx) override {
    BLImage img;
    BLImageInfo img_info{};
    BLImageDecoder decoder;

    FAIL_ON_ERROR(BLFileSystem::read_file(_image_path.data(), _image_data));
    FAIL_ON_ERROR(_image_codec.find_by_data(_image_data));
    FAIL_ON_ERROR(_image_codec.create_decoder(&decoder));

    FAIL_ON_ERROR(decoder.read_info(img_info, _image_data));
    FAIL_ON_ERROR(decoder.read_frame(img, _image_data));

    ZeroBench::String image_info_str;
    stringify_image_info(image_info_str, img_info);
    set_label(1, image_info_str);

    ZeroBench::String pixel_format_str;
    stringify_pixel_format(pixel_format_str, img.format());
    set_label(2, pixel_format_str);
  }

  void run(ZeroBench::Context& ctx) override {
    BLImage img;
    BLImageDecoder decoder;

    FAIL_ON_ERROR(_image_codec.create_decoder(&decoder));
    FAIL_ON_ERROR(decoder.read_frame(img, _image_data));

    ctx.end_now();
    ctx.set_value(0, _image_data.size());
    ctx.set_value(1, static_cast<unsigned>(img.width()) * static_cast<unsigned>(img.height()));
  }

  void teardown() override {
    _image_data.reset();
    _image_codec.reset();
  }
};

class ImageEncoderOptions {
public:
  BLImageCodec codec;
  uint32_t compression;
  uint32_t value_index;
};

class ImageEncoderBenchmark : public ZeroBench::Benchmark {
public:
  BLString _image_path;
  BLImage _image;
  BLSpan<const ImageEncoderOptions> _options {};
  size_t _file_size {};

  ImageEncoderBenchmark(BLStringView name, BLStringView path, BLSpan<const ImageEncoderOptions> options)
    : ZeroBench::Benchmark(),
      _options(options) {
    set_label(0u, name.data(), name.size());
    _image_path.assign(path);
  }

  void prepare(ZeroBench::Context& ctx) override {
    BLArray<uint8_t> img_data;
    BLImageInfo img_info;

    FAIL_ON_ERROR(BLFileSystem::read_file(_image_path.data(), img_data));
    FAIL_ON_ERROR(_image.read_from_data_with_info(img_data, &img_info));

    _file_size = img_data.size();

    ZeroBench::String image_info_str;
    stringify_image_info(image_info_str, img_info);
    set_label(1, image_info_str);

    ZeroBench::String pixel_format_str;
    stringify_pixel_format(pixel_format_str, _image.format());
    set_label(2, pixel_format_str);
  }

  void run(ZeroBench::Context& ctx) override {
    ctx.set_value(0, _file_size);
    ctx.set_value(1, static_cast<unsigned>(_image.width()) * static_cast<unsigned>(_image.height()));

    for (const auto& option : _options) {
      BLImageEncoder encoder;
      FAIL_ON_ERROR(option.codec.create_encoder(&encoder));

      if (option.compression != 0xFFFFFFFFu) {
        FAIL_ON_ERROR(encoder.set_property("compression", option.compression));
      }

      ZeroBench::Timer timer;
      BLArray<uint8_t> buffer;

      timer.start();
      BLResult result = encoder.write_frame(buffer, _image);
      uint64_t t = timer.elapsed();

      FAIL_ON_ERROR(result);

      ctx.set_value(option.value_index + 0u, buffer.size());
      ctx.set_value(option.value_index + 1u, t);
    }
  }

  void teardown() override {
    _image.reset();
  }
};

} // {bl::Benchmarks}

static bool has_suffix(BLStringView file_name, BLStringView ext) noexcept {
  if (file_name.size() <= ext.size()) {
    return false;
  }

  const char* a_data = file_name.data() + file_name.size() - ext.size();
  const char* b_data = ext.data() + ext.size() - ext.size();

  for (size_t i = 0; i < ext.size(); i++) {
    uint32_t a = static_cast<uint8_t>(a_data[i]);
    uint32_t b = static_cast<uint8_t>(b_data[i]);

    if (a >= uint32_t('a') && a <= uint32_t('z')) a -= uint32_t('a') - uint32_t('A');
    if (b >= uint32_t('a') && a <= uint32_t('z')) b -= uint32_t('a') - uint32_t('A');

    if (a != b) {
      return false;
    }
  }

  return true;
};

static std::optional<uint32_t> parse_u32(BLStringView s) noexcept {
  uint32_t value = 0;

  const char* p = s.data();
  const char* p_end = p + s.size();

  if (p == p_end) {
    return {};
  }

  do {
    uint32_t c = static_cast<uint32_t>(static_cast<uint8_t>(*p++)) - static_cast<uint32_t>('0');
    if (c > 9)
      return {};
    value = value * 10u + c;
  } while (p != p_end);
  return value;
}

int main(int argc, char* argv[]) {
  using namespace bl::Benchmarks;

  std::vector<ImageEncoderOptions> encode_options;
  ZeroBench::Runner runner(argc, argv);

  const char* path = runner.cmd_line().get_arg("--path", nullptr);
  if (argc == 2 && argv[1][0] != '-') {
    path = argv[1];
  }

  bool compact = runner.cmd_line().has_arg("--compact");
  const char* encode_str = runner.cmd_line().get_arg("--encode", nullptr);

  std::vector<ZeroBench::BenchmarkRef> benchmarks;

  runner.set_label(0, "Image");
  if (!compact) {
    runner.set_label(1, "Image Info");
  }
  runner.set_label(2, "Format");

  runner.add_metric("File Size", {
    .color = ZeroBench::Color::kBrightCyan,
    .value_kind = ZeroBench::ValueKind::kBytes,
    .value_index = 0,
    .aggregate = ZeroBench::Aggregate::kStatic,
    .scale = ZeroBench::Scale::kDefault
  });

  runner.add_metric("Pixels", {
    .color = ZeroBench::kDefaultMetricColor,
    .value_kind = ZeroBench::ValueKind::kPixels,
    .value_index = 1,
    .aggregate = ZeroBench::Aggregate::kStatic,
    .scale = ZeroBench::Scale::kDefault
  });

  if (encode_str) {
    uint32_t value_index = 2;

    // Parse encode parameters, codecs separated by ',' and compression level after '-'.
    BLStringView s{encode_str, strlen(encode_str)};
    while (!s.is_empty()) {
      size_t comma_index = s.index_of(',');
      BLStringView part{s.data(), comma_index >= s.size() ? s.size() : comma_index};

      BLStringView codec_str = part;
      std::optional<uint32_t> level;

      size_t level_index = codec_str.index_of('-');
      if (level_index < codec_str.size()) {
        BLStringView level_str = codec_str.slice(level_index + 1u);
        level = parse_u32(level_str);
        codec_str = codec_str.slice(0u, level_index);
        if (!level.has_value()) {
          printf("Invalid --encode argument: Compresssion level '%*s' cannot be parsed as uint32 value\n",
            static_cast<int>(level_str.size()), level_str.data());
          return 1;
        }
      }

      BLImageCodec codec;
      BLResult result = codec.find_by_name(codec_str);
      if (result != BL_SUCCESS) {
        printf("Invalid --encode argument: Codec '%*s' not available\n",
          static_cast<int>(codec_str.size()), codec_str.data());
        return 1;
      }

      if (codec.name().equals("PNG") && !level.has_value()) {
        for (uint32_t level : {1u, 2u, 4u, 6u, 8u, 10u, 12u}) {
          encode_options.emplace_back(codec, level, value_index);
          value_index += 2;
        }
      }
      else {
        encode_options.emplace_back(codec, level.has_value() ? level.value() : 0xFFFFFFFFu, value_index);
        value_index += 2;
      }

      s = s.slice(comma_index < s.size() ? comma_index + 1 : s.size());
    }

    if (encode_options.empty()) {
      printf("Invalid --encode argument: No encoders provided\n");
      return 1;
    }

    for (const auto& option : encode_options) {
      BLString name_column;
      BLString time_column;

      if (option.compression != 0xFFFFFFFFu) {
        name_column.append_format("%s L%u", option.codec.name().data(), option.compression);
        time_column.append_format("%s T%u", option.codec.name().data(), option.compression);
      }
      else {
        name_column.append_format("%s Out", option.codec.name().data());
        time_column.append_format("%s T", option.codec.name().data());
      }

      runner.add_metric(name_column.data(), {
        .color = ZeroBench::Color::kBrightCyan,
        .value_kind = ZeroBench::ValueKind::kBytes,
        .value_index = static_cast<uint8_t>(option.value_index + 0u),
        .aggregate = ZeroBench::Aggregate::kStatic,
        .scale = ZeroBench::Scale::kDefault
      });

      runner.add_metric(time_column.data(), {
        .color = ZeroBench::kOtherDurationColor,
        .value_kind = ZeroBench::ValueKind::kDuration,
        .value_index = static_cast<uint8_t>(option.value_index + 1u),
        .aggregate = ZeroBench::Aggregate::kP50,
        .scale = ZeroBench::Scale::kDefault
      });
    }
  }
  else {
    runner.add_time_metrics();
  }

  auto make_bench = [&](BLStringView name, BLStringView path) {
    if (encode_str) {
      return ZeroBench::BenchmarkRef::make<ImageEncoderBenchmark>(name, path,
        BLSpan<const ImageEncoderOptions>{encode_options.data(), encode_options.size()});
    }
    else {
      return ZeroBench::BenchmarkRef::make<ImageDecoderBenchmark>(name, path);
    }
  };

  if (path) {
    BLFileInfo entry_info;
    BLResult result = BLFileSystem::get_file_info(path, &entry_info);

    if (result != BL_SUCCESS) {
      printf("Failed to access the provided path %s: %s\n", path, bl_result_as_string(result));
      return 1;
    }

    if (entry_info.is_regular()) {
      BLStringView path_sv{path, strlen(path)};
      benchmarks.push_back(make_bench(path_sv, path_sv));
    }
    else if (entry_info.is_directory()) {
      walk_directory(BLString(path), [&](const BLString& full_path, const BLString& rel_path) {
        if (has_suffix(rel_path.span(), BLStringView{".bmp", 4}) ||
            has_suffix(rel_path.span(), BLStringView{".png", 4}) ||
            has_suffix(rel_path.span(), BLStringView{".jpg", 4}) ||
            has_suffix(rel_path.span(), BLStringView{".jpeg", 5}) ||
            has_suffix(rel_path.span(), BLStringView{".qoi", 4})
        ) {
          benchmarks.push_back(make_bench(rel_path.span(), full_path.span()));
        }
      });
    }
    else {
      printf("The provided path '%s' is an unsupported object\n", path);
      return 1;
    }
  }

  if (benchmarks.size() == 0) {
    printf("No files to benchmark: Use --path <path> to specify a directory where to look for images\n");
    return 1;
  }

  std::sort(benchmarks.begin(), benchmarks.end(),
    [](const ZeroBench::BenchmarkRef& a, const ZeroBench::BenchmarkRef& b) -> bool { return a->name().less(b->name()); }
  );

  return runner.run(benchmarks.data(), benchmarks.size());
}
