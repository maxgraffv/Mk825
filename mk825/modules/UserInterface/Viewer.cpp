// mk825_viewer: started by mk825::Window.
// fd 0 is a socket, every byte means "reload"; EOF means the owner is gone.
// fd 3 is the shared memory segment, argv[1] its size in bytes.

#include "UserInterface/SharedFrame.h"

#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QRasterWindow>
#include <QScreen>
#include <QSocketNotifier>

#include <cstdlib>
#include <cstring>
#include <thread>

#include <sys/mman.h>
#include <unistd.h>

using mk825::ui::SharedFrameHeader;
using mk825::ui::kPixelOffset;

class Viewer : public QRasterWindow
{
    public:
        Viewer(const uint8_t* shm, size_t size) : _shm(shm), _size(size) {}

        // Copies the current frame out of shared memory. Returns true if the image size changed.
        bool load()
        {
            const auto* h = reinterpret_cast<const SharedFrameHeader*>(_shm);
            const QSize before = _image.size();

            for (;;) {
                const uint32_t seq = h->seq.load(std::memory_order_acquire);
                if (seq & 1) {
                    std::this_thread::yield();
                    continue;
                }

                const int w = h->width.load(std::memory_order_relaxed);
                const int hgt = h->height.load(std::memory_order_relaxed);
                const int c = h->channels.load(std::memory_order_relaxed);
                const QImage::Format format = c == 1 ? QImage::Format_Grayscale8
                                            : c == 3 ? QImage::Format_RGB888
                                            : c == 4 ? QImage::Format_RGBA8888
                                                     : QImage::Format_Invalid;
                const size_t row = static_cast<size_t>(w) * c;
                if (format == QImage::Format_Invalid || w <= 0 || hgt <= 0
                    || kPixelOffset + row * hgt > _size)
                    return false;

                if (_image.size() != QSize(w, hgt) || _image.format() != format)
                    _image = QImage(w, hgt, format);

                // QImage rows are 4-byte aligned, shared memory rows are packed
                const uint8_t* src = _shm + kPixelOffset;
                for (int y = 0; y < hgt; ++y)
                    std::memcpy(_image.scanLine(y), src + y * row, row);

                std::atomic_thread_fence(std::memory_order_acquire);
                if (h->seq.load(std::memory_order_relaxed) == seq)
                    return _image.size() != before;
            }
        }

        void fitToImage()
        {
            QSize s = _image.isNull() ? QSize(640, 480) : _image.size();
            const QSize avail = screen()->availableGeometry().size() * 0.8;
            if (s.width() > avail.width() || s.height() > avail.height())
                s = s.scaled(avail, Qt::KeepAspectRatio);
            resize(s);
        }

    protected:
        void paintEvent(QPaintEvent*) override
        {
            QPainter p(this);
            p.fillRect(QRect(QPoint(0, 0), size()), Qt::black);
            if (_image.isNull())
                return;

            const QSize s = _image.size().scaled(size(), Qt::KeepAspectRatio);
            const QPoint origin((width() - s.width()) / 2, (height() - s.height()) / 2);
            p.drawImage(QRect(origin, s), _image);
        }

    private:
        const uint8_t* _shm;
        size_t _size;
        QImage _image;
};

int main(int argc, char** argv)
{
    if (argc < 2)
        return 1;

    const size_t size = std::strtoull(argv[1], nullptr, 10);
    void* shm = mmap(nullptr, size, PROT_READ, MAP_SHARED, 3, 0);
    if (shm == MAP_FAILED)
        return 1;
    ::close(3);

    QGuiApplication app(argc, argv);

    Viewer viewer(static_cast<const uint8_t*>(shm), size);
    viewer.setTitle("mk825");
    viewer.load();
    viewer.fitToImage();
    viewer.show();
    viewer.raise();
    viewer.requestActivate();

    QSocketNotifier notifier(0, QSocketNotifier::Read);
    QObject::connect(&notifier, &QSocketNotifier::activated, [&] {
        char buf[256];
        if (::read(0, buf, sizeof(buf)) <= 0) {
            app.quit();
            return;
        }
        if (viewer.load())
            viewer.fitToImage();
        viewer.update();
    });

    return app.exec();
}
