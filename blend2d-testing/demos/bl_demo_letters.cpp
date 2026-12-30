#include <blend2d/blend2d.h>
#include <blend2d-testing/demos/bl_qt_headers.h>
#include <blend2d-testing/demos/bl_qt_canvas.h>
#include <blend2d-testing/resources/abeezee_regular_ttf.h>

#include <cmath>
#include <utility>

static constexpr double kGravity = 1.65;
static constexpr int kFrameRate = 120;
static constexpr double kFrameStep = 1.0 / kFrameRate;
static constexpr double kAppearanceDuration = 50.0 * kFrameStep;
static constexpr char kCharacters[] =
  "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
  "abcdefghijklmnopqrstuvwxyz"
  "0123456789!@#$%^&*";

struct LetterShape {
  BLPath bl_path;
  QPainterPath qt_path;
  double half_width;
  double height;
};

struct Letter {
  // Position of the outline's bottom center, in canvas fractions.
  BLPoint position;
  BLPoint velocity;
  double appearance = 0.0;
  double target_size;
  double restitution;
  int bounces_left;
  qsizetype shape_index;
  BLRgba32 color;

  double opacity() const noexcept { return appearance * (2.0 - appearance); }

  BLMatrix2D transform(const LetterShape& shape, double width, double height) const noexcept {
    double size = target_size * (0.12 + 0.88 * opacity());
    double x = position.x * width;
    // Grow around the center of the full-size outline during the launch.
    double y = position.y * height - (target_size - size) * shape.height * 0.5;
    return BLMatrix2D(size, 0.0, 0.0, size, x, y);
  }

  void advance(double dt) noexcept {
    appearance = bl_min(appearance + dt / kAppearanceDuration, 1.0);
    position.x += velocity.x * dt;

    if (bounces_left && position.y + (velocity.y + 0.5 * kGravity * dt) * dt >= 1.0) {
      // Resolve contact at the exact time of impact, then use the rest of the frame for the rebound.
      double impact_speed = std::sqrt(velocity.y * velocity.y + 2.0 * kGravity * (1.0 - position.y));
      double impact_time = (impact_speed - velocity.y) / kGravity;
      dt = bl_max(dt - impact_time, 0.0);
      position.y = 1.0;
      velocity.y = -impact_speed * restitution;
      bounces_left--;
    }

    position.y += (velocity.y + 0.5 * kGravity * dt) * dt;
    velocity.y += kGravity * dt;
  }
};

static QPainterPath glyph_path_to_qt(const BLPath& path) {
  QPainterPath result;
  result.setFillRule(Qt::WindingFill);

  // OpenType glyph outlines use lines, quadratic curves, and cubic curves.
  for (BLPathIterator it(path); it.has_command();) {
    const BLPoint* v = it.vertex_ptr();
    BLPathCmd command = it.command();
    switch (command) {
      case BL_PATH_CMD_MOVE:
        result.moveTo(v[0].x, v[0].y);
        break;

      case BL_PATH_CMD_LINE:
        result.lineTo(v[0].x, v[0].y);
        break;

      case BL_PATH_CMD_QUAD:
        result.quadTo(v[0].x, v[0].y, v[1].x, v[1].y);
        break;

      case BL_PATH_CMD_CUBIC:
        result.cubicTo(v[0].x, v[0].y, v[1].x, v[1].y, v[2].x, v[2].y);
        break;

      case BL_PATH_CMD_CLOSE:
        result.closeSubpath();
        break;

      default:
        return QPainterPath();
    }
    it.advance_non_conic(command);
  }

  return result;
}

class MainWindow : public QWidget {
public:
  static constexpr int kMaxLetters = 1000;

  QTimer _timer;
  QComboBox _renderer_select;
  QComboBox _comp_op_select;
  QCheckBox _limit_fps_check;
  QCheckBox _pause_check;
  QLineEdit _font_name;
  QPushButton _select_font_button;
  QPushButton _builtin_font_button;
  QLabel _font_status;
  QSlider _max_count {Qt::Horizontal};
  QSlider _max_size {Qt::Horizontal};
  QSpinBox _speed;
  QBLCanvas _canvas;

  QString _font_path;
  QList<LetterShape> _shapes;
  BLRandom _rnd {1234};
  Letter _letters[kMaxLetters];
  size_t _letter_count = 0;
  double _spawn_credit = 1.0;

  MainWindow() {
    setWindowTitle("bl_demo_letters");

    QBLCanvas::init_renderer_select_box(&_renderer_select);
    _comp_op_select.addItem("Plus", int(BL_COMP_OP_PLUS));
    _comp_op_select.addItem("Src Over", int(BL_COMP_OP_SRC_OVER));
    _comp_op_select.addItem("Screen", int(BL_COMP_OP_SCREEN));
    _comp_op_select.addItem("Lighten", int(BL_COMP_OP_LIGHTEN));
    _comp_op_select.addItem("Src Atop", int(BL_COMP_OP_SRC_ATOP));
    _comp_op_select.addItem("Hard Light", int(BL_COMP_OP_HARD_LIGHT));
    _comp_op_select.addItem("Difference", int(BL_COMP_OP_DIFFERENCE));
    _comp_op_select.addItem("Exclusion", int(BL_COMP_OP_EXCLUSION));

    _font_name.setReadOnly(true);
    _select_font_button.setText("Select...");
    _builtin_font_button.setText("Use Built-In");
    _font_status.setText("The selected font has no outlines for the demo characters.");

    _max_count.setRange(0, kMaxLetters);
    _max_count.setValue(72);
    _max_count.setAccessibleName("Max Letters");
    _max_size.setRange(12, 144);
    _max_size.setValue(76);
    _max_size.setAccessibleName("Max Size");
    QLabel* count_value = new QLabel(QString::number(_max_count.value()));
    QLabel* size_value = new QLabel(QString::number(_max_size.value()) + " px");
    _speed.setRange(25, 200);
    _speed.setValue(100);
    _speed.setSuffix("%");
    _limit_fps_check.setText("Limit FPS");
    _limit_fps_check.setChecked(true);
    _pause_check.setText("Pause");

    QGridLayout* grid = new QGridLayout();
    grid->setContentsMargins(5, 5, 5, 5);
    grid->setSpacing(5);
    grid->addWidget(new QLabel("Renderer:"), 0, 0);
    grid->addWidget(&_renderer_select, 0, 1);
    grid->addWidget(new QLabel("Comp Op:"), 0, 2);
    grid->addWidget(&_comp_op_select, 0, 3);
    grid->addWidget(&_limit_fps_check, 0, 5);
    grid->addWidget(&_pause_check, 0, 6);
    grid->addWidget(new QLabel("Font:"), 1, 0);
    grid->addWidget(&_font_name, 1, 1, 1, 4);
    grid->addWidget(&_select_font_button, 1, 5);
    grid->addWidget(&_builtin_font_button, 1, 6);
    grid->addWidget(new QLabel("Max Letters:"), 2, 0);
    grid->addWidget(&_max_count, 2, 1, 1, 4);
    grid->addWidget(count_value, 2, 5);
    grid->addWidget(new QLabel("Speed:"), 2, 6);
    grid->addWidget(new QLabel("Max Size:"), 3, 0);
    grid->addWidget(&_max_size, 3, 1, 1, 4);
    grid->addWidget(size_value, 3, 5);
    grid->addWidget(&_speed, 3, 6);
    grid->addWidget(&_font_status, 4, 1, 1, 6);
    grid->setColumnStretch(4, 1);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addLayout(grid);
    layout->addWidget(&_canvas);

    _canvas.on_render_blend2d = [this](BLContext& ctx) { on_render_blend2d(ctx); };
    _canvas.on_render_qt = [this](QPainter& ctx) { on_render_qt(ctx); };

    _timer.setTimerType(Qt::PreciseTimer);
    _timer.setInterval(1000 / kFrameRate);
    connect(&_timer, &QTimer::timeout, this, &MainWindow::on_timer);
    connect(&_renderer_select, &QComboBox::currentIndexChanged, this, [this](int index) {
      _canvas.set_renderer_type(_renderer_select.itemData(index).toUInt());
    });
    connect(&_comp_op_select, &QComboBox::currentIndexChanged, this, [this] { redraw(); });
    connect(&_select_font_button, &QPushButton::clicked, this, &MainWindow::select_font);
    connect(&_builtin_font_button, &QPushButton::clicked, this, &MainWindow::load_builtin_font);
    connect(&_max_count, &QSlider::valueChanged, this, [count_value](int count) {
      count_value->setNum(count);
    });
    connect(&_max_size, &QSlider::valueChanged, this, [size_value](int size) {
      size_value->setText(QString::number(size) + " px");
    });
    connect(&_limit_fps_check, &QCheckBox::toggled, this, [this](bool limit) {
      _timer.setInterval(limit ? 1000 / kFrameRate : 0);
    });
    connect(&_pause_check, &QCheckBox::toggled, this, &MainWindow::update_timer);

    load_builtin_font();
  }

  void showEvent(QShowEvent* event) override {
    QWidget::showEvent(event);
    update_timer();
  }

  void hideEvent(QHideEvent* event) override {
    _timer.stop();
    QWidget::hideEvent(event);
  }

  void update_timer() {
    if (isVisible() && !_pause_check.isChecked())
      _timer.start();
    else
      _timer.stop();
  }

  void load_builtin_font() {
    BLFontData data;
    BLFontFace face;
    if (data.create_from_data(resource_abeezee_regular_ttf, sizeof(resource_abeezee_regular_ttf)) == BL_SUCCESS &&
        face.create_from_data(data, 0) == BL_SUCCESS) {
      set_font(face, QString());
    }
    else {
      QMessageBox::warning(this, "Font", "Could not load the built-in ABeeZee font.");
    }
  }

  void select_font() {
    QString directory = _font_path.isEmpty() ? QString() : QFileInfo(_font_path).absolutePath();
    QString path = QFileDialog::getOpenFileName(this, "Select Font", directory, "Font Files (*.ttf *.otf *.ttc *.otc)");
    if (path.isEmpty())
      return;

    BLFontFace face;
    if (face.create_from_file(path.toUtf8().constData()) == BL_SUCCESS) {
      set_font(face, path);
    }
    else {
      QMessageBox::warning(this, "Font", QString("Could not load %1.").arg(QFileInfo(path).fileName()));
    }
  }

  void set_font(const BLFontFace& face, const QString& path) {
    _font_path = path;
    const BLString& name = face.full_name();
    _font_name.setText(name.is_empty() ? QFileInfo(path).fileName() : QString::fromUtf8(name.data(), qsizetype(name.size())));
    _font_name.setToolTip(path);
    _builtin_font_button.setEnabled(!path.isEmpty());
    rebuild_shapes(face);
  }

  void rebuild_shapes(const BLFontFace& face) {
    _shapes.clear();
    _letter_count = 0;
    _spawn_credit = 1.0;

    BLFont font;
    BLGlyphBuffer buffer;
    if (font.create_from_face(face, 1.0) == BL_SUCCESS &&
        buffer.set_latin1_text(kCharacters) == BL_SUCCESS &&
        font.map_text_to_glyphs(buffer) == BL_SUCCESS) {
      for (size_t i = 0; i < buffer.size(); i++) {
        BLGlyphId glyph_id = buffer.content()[i];
        if (glyph_id == 0)
          continue;

        LetterShape shape;
        BLBox bounds;
        if (font.get_glyph_outlines(glyph_id, shape.bl_path) != BL_SUCCESS ||
            shape.bl_path.is_empty() || shape.bl_path.get_ink_bounding_box(&bounds) != BL_SUCCESS) {
          continue;
        }

        double width = bounds.x1 - bounds.x0;
        double height = bounds.y1 - bounds.y0;
        if (width <= 0.0 || height <= 0.0)
          continue;

        // Center horizontally and anchor the bottom edge at y=0 for collision and drawing.
        double scale = 1.0 / bl_max(width, height);
        double center_x = bounds.x0 + width * 0.5;
        if (shape.bl_path.transform(BLMatrix2D(scale, 0.0, 0.0, scale, -center_x * scale, -bounds.y1 * scale)) != BL_SUCCESS)
          continue;

        shape.qt_path = glyph_path_to_qt(shape.bl_path);
        if (shape.qt_path.isEmpty())
          continue;

        shape.half_width = width * scale * 0.5;
        shape.height = height * scale;
        _shapes.append(std::move(shape));
      }
    }

    _font_status.setVisible(_shapes.isEmpty());
    redraw();
  }

  double max_spawn_size() const noexcept {
    double canvas_limit = 0.26 * bl_min(_canvas.image_width(), _canvas.image_height());
    return bl_min(_max_size.value() * _canvas.devicePixelRatioF(), canvas_limit);
  }

  Letter make_letter(double max_size, double canvas_height) noexcept {
    Letter letter;
    letter.shape_index = qsizetype(_rnd.next_double() * double(_shapes.size()));
    letter.target_size = max_size * (0.28 + 0.72 * _rnd.next_double());
    letter.restitution = 0.5 + 0.5 * _rnd.next_double();
    letter.bounces_left = 1 + int(_rnd.next_uint32() & 1u);

    double letter_height = _shapes[letter.shape_index].height * letter.target_size;
    letter.position.reset(0.5, 0.5 + letter_height * 0.5 / canvas_height);

    double jump_height = 0.16 + 0.19 * _rnd.next_double();
    double launch_speed = std::sqrt(2.0 * kGravity * jump_height);
    double impact_speed = std::sqrt(launch_speed * launch_speed + 2.0 * kGravity * (1.0 - letter.position.y));
    double time_to_last_bounce = (launch_speed + impact_speed) / kGravity;
    if (letter.bounces_left == 2)
      time_to_last_bounce += 2.0 * impact_speed * letter.restitution / kGravity;

    // Reach the outer part of the canvas on the last bounce, leaving time to see each arc.
    double travel = 0.28 + 0.17 * _rnd.next_double();
    double direction = (_rnd.next_uint32() & 1u) ? -1.0 : 1.0;
    letter.velocity.reset(direction * travel / time_to_last_bounce, -launch_speed);

    int hue = int(_rnd.next_uint32() % 360u);
    int saturation = 150 + int(_rnd.next_uint32() % 76u);
    letter.color = BLRgba32(QColor::fromHsv(hue, saturation, 255).rgba());
    return letter;
  }

  void advance_letters(double dt) {
    double width = _canvas.image_width();
    double height = _canvas.image_height();
    if (width <= 0.0 || height <= 0.0 || _shapes.isEmpty())
      return;

    size_t kept = 0;
    for (size_t i = 0; i < _letter_count; i++) {
      Letter& letter = _letters[i];
      letter.advance(dt);

      const LetterShape& shape = _shapes[letter.shape_index];
      BLMatrix2D transform = letter.transform(shape, width, height);
      double half_width = shape.half_width * transform.m00;
      double x = transform.m20;
      double top = transform.m21 - shape.height * transform.m11;
      if (x + half_width <= 0.0 || x - half_width >= width || top >= height)
        continue;

      _letters[kept++] = letter;
    }

    _letter_count = kept;

    // Pace emission by simulation time so letters enter at a steady rate in either FPS mode.
    size_t max_count = size_t(_max_count.value());
    _spawn_credit += dt * bl_max(4.0, double(max_count) * 0.5);
    size_t spawn_count = size_t(_spawn_credit);
    _spawn_credit -= double(spawn_count);

    if (_letter_count >= max_count)
      return;

    size_t end = bl_min(_letter_count + spawn_count, max_count);
    double max_size = max_spawn_size();
    while (_letter_count < end)
      _letters[_letter_count++] = make_letter(max_size, height);
  }

  void on_timer() {
    advance_letters(kFrameStep * (double(_speed.value()) / 100.0));
    redraw();
  }

  BLCompOp comp_op() const noexcept { return BLCompOp(_comp_op_select.currentData().toInt()); }

  void on_render_blend2d(BLContext& ctx) noexcept {
    ctx.fill_all(BLRgba32(0xFF000000u));
    ctx.set_comp_op(comp_op());

    double width = _canvas.image_width();
    double height = _canvas.image_height();
    for (size_t i = 0; i < _letter_count; i++) {
      const Letter& letter = _letters[i];
      const LetterShape& shape = _shapes[letter.shape_index];
      ctx.set_transform(letter.transform(shape, width, height));
      ctx.set_fill_alpha(letter.opacity());
      ctx.fill_path(shape.bl_path, letter.color);
    }
  }

  void on_render_qt(QPainter& ctx) noexcept {
    int width = _canvas.image_width();
    int height = _canvas.image_height();
    ctx.fillRect(0, 0, width, height, Qt::black);
    ctx.setRenderHint(QPainter::Antialiasing);
    ctx.setCompositionMode(bl_comp_op_to_qt_composition_mode(comp_op()));

    for (size_t i = 0; i < _letter_count; i++) {
      const Letter& letter = _letters[i];
      const LetterShape& shape = _shapes[letter.shape_index];
      BLMatrix2D transform = letter.transform(shape, width, height);
      ctx.setTransform(QTransform(transform.m00, 0.0, 0.0, transform.m11, transform.m20, transform.m21));
      ctx.setOpacity(letter.opacity());
      ctx.fillPath(shape.qt_path, QBrush(bl_rgba_to_qcolor(letter.color)));
    }
  }

  void redraw() {
    if (!_canvas.isVisible() || _canvas.image_width() <= 0 || _canvas.image_height() <= 0)
      return;

    _canvas.update_canvas(true);
    QString title = QString::asprintf("bl_demo_letters [%dx%d] [N=%zu] [RenderTime=%.2fms FPS=%.1f]",
      _canvas.image_width(), _canvas.image_height(), _letter_count, _canvas.average_render_time(), _canvas.fps());
    if (title != windowTitle())
      setWindowTitle(title);
  }
};

int main(int argc, char* argv[]) {
  QApplication app(argc, argv);
  MainWindow win;
  win.setMinimumSize(QSize(480, 340));
  win.resize(QSize(760, 620));
  win.show();
  return app.exec();
}
