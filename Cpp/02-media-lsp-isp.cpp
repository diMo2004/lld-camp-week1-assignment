// 02-media-lsp-isp.cpp
// Messy starter: Fat interface + LSP surprises (violates ISP + LSP)

#include <iostream>
#include <string>
#include <stdexcept>

using namespace std;

class IPlayableState {
    public:
    virtual ~IPlayableState() = default;
    virtual bool isPlaying() const = 0;
};

class ILiveState {
    public:
    virtual ~ILiveState() = default;
    virtual bool isLive() const = 0; 
};

class Play {
    public:
    virtual ~Play() = default;
    virtual void play(const string& source) = 0;
};

class Pause {
    public:
    virtual ~Pause() = default;
    virtual void pause() = 0;
};

class Record {
    public:
    virtual ~Record() = default;
    virtual void record(const string& destination) = 0;
};

class StreamLive {
    public:
    virtual ~StreamLive() = default;
    virtual void streamLive(const string& url) = 0;
};

class Download {
    public:
    virtual ~Download() = default;
    virtual void download(const string& source) = 0;
};

class AudioPlayer : public IPlayableState, public Play, public Pause, public Download {
    bool playing{false};
    public:
    void play(const string& source) override { (void)source; playing = true; }
    void pause() override { playing = false; }
    void download(const string& url) override { (void)url; /* pretend */ }
    bool isPlaying() const { return playing; }
};

class CameraLiveStream : public Pause, public Record, public StreamLive, public ILiveState{
    bool liveStarted{false};
    public:
    void pause() override { liveStarted = false; }
    void record(const string& dest) override { (void)dest; /* pretend */ }
    void streamLive(const string& url) override { (void)url; liveStarted = true; }
    bool isLive() const { return liveStarted; }
};

class CameraPlayer : public IPlayableState, public Play, public Pause{
    bool playing{false};
    public:
    void play(const string& source) override { (void)source; playing = true; }
    void pause() override { playing = false; }
    bool isPlaying() const { return playing; }
};

class CameraStreamPlayer : public Play{
    public:
    CameraPlayer cp;
    CameraLiveStream cls;
    void play(const string& src) override {
        cls.streamLive(src);
        cp.play(src);
    }
};

int main() {
    AudioPlayer ap;
    ap.play("song.mp3");
    cout << "Audio playing: " << boolalpha << ap.isPlaying() << "\n";
    ap.pause();

    CameraStreamPlayer cam;
    cam.play("rtsp://camera");
    return 0;
}
