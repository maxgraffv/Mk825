// AVFoundation camera, available only on Apple platforms
#if defined(__APPLE__)

#import <AVFoundation/AVFoundation.h>
#include "BuiltIn.h"

#include <functional>
#include <stdexcept>

using FrameCallback = std::function<void(const uint8_t* bgra, size_t bytes_per_row, int w, int h)>;

@interface MKFrameDelegate : NSObject <AVCaptureVideoDataOutputSampleBufferDelegate>
{
@public
    FrameCallback onFrame;
}
@end

@implementation MKFrameDelegate
- (void)captureOutput:(AVCaptureOutput*)output
didOutputSampleBuffer:(CMSampleBufferRef)sampleBuffer
       fromConnection:(AVCaptureConnection*)connection
{
    CVPixelBufferRef px = CMSampleBufferGetImageBuffer(sampleBuffer);
    CVPixelBufferLockBaseAddress(px, kCVPixelBufferLock_ReadOnly);

    auto* base = static_cast<const uint8_t*>(CVPixelBufferGetBaseAddress(px));
    if (onFrame)
        onFrame(base, CVPixelBufferGetBytesPerRow(px),
                (int)CVPixelBufferGetWidth(px), (int)CVPixelBufferGetHeight(px));

    CVPixelBufferUnlockBaseAddress(px, kCVPixelBufferLock_ReadOnly);
}
@end

struct BuiltInCamera::Impl
{
    AVCaptureSession* session = nil;
    AVCaptureVideoDataOutput* output = nil;
    MKFrameDelegate* delegate = nil;
    dispatch_queue_t queue = nil;
};

BuiltInCamera::BuiltInCamera()
: ACamera(1280, 720, 3), _impl(std::make_unique<Impl>())
{
}

BuiltInCamera::~BuiltInCamera() { stop(); }

static void ensure_camera_access()
{
    if ([AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeVideo] == AVAuthorizationStatusNotDetermined) {
        dispatch_semaphore_t done = dispatch_semaphore_create(0);
        [AVCaptureDevice requestAccessForMediaType:AVMediaTypeVideo
                                 completionHandler:^(BOOL) { dispatch_semaphore_signal(done); }];
        dispatch_semaphore_wait(done, DISPATCH_TIME_FOREVER);
    }
    if ([AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeVideo] != AVAuthorizationStatusAuthorized)
        throw std::runtime_error("BuiltInCamera: camera access denied");
}

void BuiltInCamera::stream()
{
    ensure_camera_access();

    // Explicitly the built-in camera, otherwise macOS may pick an iPhone (Continuity Camera)
    AVCaptureDeviceDiscoverySession* discovery = [AVCaptureDeviceDiscoverySession
        discoverySessionWithDeviceTypes:@[AVCaptureDeviceTypeBuiltInWideAngleCamera]
                              mediaType:AVMediaTypeVideo
                               position:AVCaptureDevicePositionUnspecified];
    AVCaptureDevice* device = discovery.devices.firstObject;
    if (!device) throw std::runtime_error("BuiltInCamera: no built-in camera");

    NSError* error = nil;
    AVCaptureDeviceInput* input = [AVCaptureDeviceInput deviceInputWithDevice:device error:&error];
    if (!input) throw std::runtime_error(error.localizedDescription.UTF8String);

    AVCaptureSession* session = [[AVCaptureSession alloc] init];
    session.sessionPreset = AVCaptureSessionPreset1280x720;
    [session addInput:input];

    AVCaptureVideoDataOutput* output = [[AVCaptureVideoDataOutput alloc] init];
    output.videoSettings = @{ (id)kCVPixelBufferPixelFormatTypeKey : @(kCVPixelFormatType_32BGRA) };
    output.alwaysDiscardsLateVideoFrames = YES;

    _impl->delegate = [[MKFrameDelegate alloc] init];
    _impl->delegate->onFrame = [this](const uint8_t* bgra, size_t bytes_per_row, int w, int h) {
        // BGRA with row padding -> packed BGR in Frame (same layout as RealSense BGR8)
        std::lock_guard<std::mutex> lock(_frame_mutex);
        if (w * h * 3 != _frame->size()) return;   // preset gave a different resolution
        uint8_t* dst = _frame->data();
        for (int y = 0; y < h; ++y) {
            const uint8_t* row = bgra + y * bytes_per_row;
            for (int x = 0; x < w; ++x) {
                *dst++ = row[4 * x + 0];
                *dst++ = row[4 * x + 1];
                *dst++ = row[4 * x + 2];
            }
        }
    };

    _impl->queue = dispatch_queue_create("mk825.builtin_camera", DISPATCH_QUEUE_SERIAL);
    [output setSampleBufferDelegate:_impl->delegate queue:_impl->queue];
    [session addOutput:output];

    [session startRunning];
    _impl->session = session;
    _impl->output = output;
    _streaming = true;
}

void BuiltInCamera::stop()
{
    if (_impl && _impl->session) {
        [_impl->session stopRunning];
        // Detach the delegate and wait for an in-flight callback, it captures `this`
        [_impl->output setSampleBufferDelegate:nil queue:nil];
        dispatch_sync(_impl->queue, ^{});
        _impl->session = nil;
        _impl->output = nil;
    }
    _streaming = false;
}

#endif // __APPLE__
