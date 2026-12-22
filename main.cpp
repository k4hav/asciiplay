// asciplay: convert a video into a colored ASCII art video
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <process.h>
#else
#include <spawn.h>
#include <sys/wait.h>
extern char** environ;
#endif

namespace fs = std::filesystem;

const std::string RAMP = " .:-=+*#%@";   // dark to bright
const int CELL_W = 8, CELL_H = 16;

// Draw every character once; frames reuse these masks
std::vector<cv::Mat> buildGlyphs() {
    std::vector<cv::Mat> glyphs;
    for (char ch : RAMP) {
        cv::Mat g = cv::Mat::zeros(CELL_H, CELL_W, CV_8UC1);
        cv::putText(g, std::string(1, ch), {0, CELL_H - 4},
                    cv::FONT_HERSHEY_SIMPLEX, 0.35, 255, 1, cv::LINE_AA);
        glyphs.push_back(g);
    }
    return glyphs;
}

void renderFrame(const cv::Mat& frame, cv::Mat& canvas,
                 const std::vector<cv::Mat>& glyphs, cv::Size grid) {
    cv::Mat colors, light;
    cv::resize(frame, colors, grid, 0, 0, cv::INTER_AREA);
    cv::cvtColor(colors, light, cv::COLOR_BGR2GRAY);

    for (int y = 0; y < grid.height; ++y) {
        for (int x = 0; x < grid.width; ++x) {
            const size_t i = light.at<uchar>(y, x) * (glyphs.size() - 1) / 255;
            const cv::Vec3b c = colors.at<cv::Vec3b>(y, x);
            const cv::Scalar color(c[0], c[1], c[2]);   // original pixel colour
            cv::Mat cell = canvas(cv::Rect(x * CELL_W, y * CELL_H, CELL_W, CELL_H));
            cv::Mat ink;
            cv::cvtColor(glyphs[i], ink, cv::COLOR_GRAY2BGR);
            cv::multiply(ink, color, cell, 1.0 / 255);
        }
    }
}

// Run another program and wait for it to finish
bool run(std::vector<std::string> args) {
#ifdef _WIN32
    for (auto& a : args)
        if (a.find(' ') != std::string::npos) a = "\"" + a + "\"";
#endif
    std::vector<char*> argv;
    for (auto& a : args) argv.push_back(&a[0]);
    argv.push_back(nullptr);
#ifdef _WIN32
    return _spawnvp(_P_WAIT, argv[0], argv.data()) == 0;
#else
    pid_t pid;
    int status = 0;
    if (posix_spawnp(&pid, argv[0], nullptr, nullptr, argv.data(), environ) != 0) return false;
    return waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
}

// Copy the original audio into the new video
bool addAudio(const std::string& video, const std::string& source, const std::string& output) {
    return run({"ffmpeg", "-y", "-loglevel", "error", "-i", video, "-i", source,
                "-map", "0:v", "-map", "1:a?", "-c:v", "libx264", "-pix_fmt", "yuv420p",
                "-c:a", "aac", "-shortest", output});
}

// Open the finished video in a popup window with sound
void play(std::string file) {
    std::vector<std::string> args = {"ffplay", "-autoexit", "-loglevel", "error",
                                     "-window_title", "asciplay", file};
    if (!run(args)) std::cerr << "Could not open ffplay. Video is saved.\n";
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage: asciplay <video> [columns]\n";
        return 1;
    }
    const std::string input = argv[1];
    const fs::path in(input);
    // exm.mp4 -> exmascii.mp4, next to the input
    const std::string output = (in.parent_path() / (in.stem().string() + "ascii.mp4")).string();
    const int cols = argc > 2 ? std::clamp(std::atoi(argv[2]), 20, 300) : 110;
    std::error_code ec;

    cv::VideoCapture cap(input);
    cv::Mat frame;
    if (!cap.isOpened() || !cap.read(frame)) {
        std::cerr << "Cannot read video: " << input << '\n';
        return 1;
    }
    double fps = cap.get(cv::CAP_PROP_FPS);
    if (fps <= 0) fps = 30;
    const long total = static_cast<long>(cap.get(cv::CAP_PROP_FRAME_COUNT));

    const cv::Size grid(cols, std::max(1, cols * frame.rows * CELL_W / (frame.cols * CELL_H)));
    cv::Mat canvas(grid.height * CELL_H, grid.width * CELL_W, CV_8UC3);

    const std::string temp = output + ".tmp.mp4";
    cv::VideoWriter writer(temp, cv::VideoWriter::fourcc('m', 'p', '4', 'v'), fps, canvas.size());
    if (!writer.isOpened()) {
        std::cerr << "Cannot create: " << output << '\n';
        return 1;
    }

    const auto glyphs = buildGlyphs();
    long done = 0;
    do {
        renderFrame(frame, canvas, glyphs, grid);
        writer.write(canvas);
        if (++done % 30 == 0)
            std::cout << "\rFrames: " << done << " / " << total << std::flush;
    } while (cap.read(frame));
    writer.release();

    std::cout << "\rFrames: " << done << ". Adding audio...\n";
    if (!addAudio(temp, input, output)) {
        std::cerr << "FFmpeg failed. Video without audio: " << temp << '\n';
        return 1;
    }
    fs::remove(temp, ec);
    std::cout << "Saved: " << output << '\n';
    play(output);
}
