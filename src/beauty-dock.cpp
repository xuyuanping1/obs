#include <obs-frontend-api.h>
#include <obs-module.h>
#include <obs.h>

#include <QLabel>
#include <QSlider>
#include <QVBoxLayout>
#include <QWidget>

#include <cstring>

namespace {
class BeautyDock final : public QWidget {
public:
    BeautyDock() {
        setObjectName("FaceCameraBeautyDock");
        auto *layout = new QVBoxLayout(this);
        auto *title = new QLabel(QStringLiteral("人像美颜"), this);
        title->setStyleSheet("font-size: 18px; font-weight: 600; padding: 6px 0;");
        layout->addWidget(title);
        layout->addWidget(make_slider(layout, "磨皮", "smooth", 35));
        layout->addWidget(make_slider(layout, "瘦脸", "slim", 20));
        layout->addWidget(make_slider(layout, "大眼", "eye", 0));
        layout->addWidget(make_slider(layout, "瘦鼻", "nose", 0));
        layout->addWidget(make_slider(layout, "肤色亮度", "skin_bright", 0, -100, 100));
        layout->addWidget(make_slider(layout, "背景虚化", "blur", 35));
        layout->addStretch();
        setMinimumWidth(260);
    }

private:
    QSlider *make_slider(QVBoxLayout *layout, const QString &label, const char *key,
                         int value, int min = 0, int max = 100) {
        auto *row = new QWidget(this);
        auto *row_layout = new QVBoxLayout(row);
        row_layout->setContentsMargins(0, 2, 0, 2);
        auto *text = new QLabel(label, row);
        auto *slider = new QSlider(Qt::Horizontal, row);
        slider->setRange(min, max);
        slider->setValue(value);
        row_layout->addWidget(text);
        row_layout->addWidget(slider);
        connect(slider, &QSlider::valueChanged, this, [key](int v) {
            apply_value(key, static_cast<double>(v) / (max_for(key)));
        });
        return slider;
    }

    static int max_for(const char *key) { return strcmp(key, "skin_bright") == 0 ? 100 : 100; }

    static void apply_value(const char *key, double value) {
        obs_source_t *scene = obs_frontend_get_current_scene();
        if (!scene)
            return;
        obs_source_t *filter = obs_source_get_filter_by_name(scene, "人像美颜（Face Camera Beauty）");
        if (!filter) {
            filter = obs_source_create_private("face_camera_beauty_filter", "人像美颜（Face Camera Beauty）", nullptr);
            if (!filter) {
                obs_source_release(scene);
                return;
            }
            obs_source_filter_add(scene, filter);
            obs_source_release(filter);
            filter = obs_source_get_filter_by_name(scene, "人像美颜（Face Camera Beauty）");
        }
        if (filter) {
            obs_data_t *settings = obs_source_get_settings(filter);
            double normalized = value;
            if (strcmp(key, "skin_bright") == 0)
                normalized = value * 2.0 - 1.0;
            obs_data_set_double(settings, key, normalized);
            obs_source_update(filter, settings);
            obs_data_release(settings);
            obs_source_release(filter);
        }
        obs_source_release(scene);
    }
};

BeautyDock *dock = nullptr;
}

void beauty_dock_init() {
    if (dock)
        return;
    dock = new BeautyDock;
    obs_frontend_add_dock_by_id("obs-face-camera-dock", "人像美颜", dock);
}

void beauty_dock_shutdown() {
    obs_frontend_remove_dock("obs-face-camera-dock");
    delete dock;
    dock = nullptr;
}
