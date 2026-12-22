// asciplay: convert a video or image into colored ASCII art
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>
#include <algorithm>
#include <cctype>
#include <cmath>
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
const int CELL_W = 10, CELL_H = 20;      // size of one character in the output

// Draw every character once, in bold; frames reuse these masks
std::vector<cv::Mat> buildGlyphs() {
    const int k = 4;  // draw large, then shrink for smooth edges
    std::vector<cv::Mat> glyphs;
    for (char ch : RAMP) {
        cv::Mat big = cv::Mat::zeros(CELL_H * k, CELL_W * k, CV_8UC1), small;
        const std::string text(1, ch);
        int base = 0;
        const cv::Size size = cv::getTextSize(text, cv::FONT_HERSHEY_SIMPLEX, 1.6, 5, &base);
        cv::putText(big, text, {(big.cols - size.width) / 2, CELL_H * k - 5 * k},
                    cv::FONT_HERSHEY_SIMPLEX, 1.6, 255, 5, cv::LINE_AA);
        cv::resize(big, small, {CELL_W, CELL_H}, 0, 0, cv::INTER_AREA);
        glyphs.push_back(small);
    }
    return glyphs;
}

// Brightness range of the picture, so dark or flat photos still show clearly
struct Levels {
    float low = 0, high = 255, gamma = 1;
    bool ready = false;

    void update(const cv::Mat& gray) {
        cv::Mat sorted = gray.reshape(1, 1).clone();
        cv::sort(sorted, sorted, cv::SORT_EVERY_ROW | cv::SORT_ASCENDING);
        const auto at = [&](double p) {
            return static_cast<float>(sorted.at<uchar>(static_cast<int>(p * (sorted.cols - 1))));
        };
        const float lo = at(0.02), hi = std::max(at(0.99), lo + 48);
        const float mid = std::clamp((at(0.5) - lo) / (hi - lo), 0.05f, 0.95f);
        const float g = std::clamp(std::log(0.3f) / std::log(mid), 0.6f, 1.6f);
        const float a = ready ? 0.08f : 1.0f;  // change slowly in videos to avoid flicker
        low += a * (lo - low);
        high += a * (hi - high);
        gamma += a * (g - gamma);
        ready = true;
    }

    float apply(float v) const {
        return std::pow(std::clamp((v - low) / (high - low), 0.0f, 1.0f), gamma);
    }
};

void renderFrame(const cv::Mat& frame, cv::Mat& canvas, const std::vector<cv::Mat>& glyphs,
                 cv::Size grid, bool bw, Levels& levels) {
    cv::Mat colors, gray, tone, soft;
    cv::resize(frame, colors, grid, 0, 0, cv::INTER_AREA);
    cv::cvtColor(colors, gray, cv::COLOR_BGR2GRAY);
    levels.update(gray);
    gray.convertTo(tone, CV_32F);
    // Sharpen so eyes, lips and other small features stay visible
    cv::GaussianBlur(tone, soft, {0, 0}, 2.0);
    cv::addWeighted(tone, 1.4, soft, -0.4, 0, tone);
    canvas.setTo(cv::Scalar::all(0));

    for (int y = 0; y < grid.height; ++y) {
        for (int x = 0; x < grid.width; ++x) {
            // Brightness sets both the character and how strongly it is lit
            const float t = levels.apply(tone.at<float>(y, x));
            const size_t i = static_cast<size_t>(t * (glyphs.size() - 1) + 0.5f);
            const float value = 255.0f * (0.12f + 0.88f * t);

            float ink[3] = {value, value, value};
            if (!bw) {  // keep the pixel's colour, with the corrected brightness
                const cv::Vec3b c = colors.at<cv::Vec3b>(y, x);
                const float peak = std::max({c[0], c[1], c[2], uchar(1)});
                const float gain = std::min(value / peak, 5.0f);
                for (int k = 0; k < 3; ++k) ink[k] = c[k] * gain;
            }

            for (int row = 0; row < CELL_H; ++row) {
                const uchar* mask = glyphs[i].ptr<uchar>(row);
                cv::Vec3b* out = canvas.ptr<cv::Vec3b>(y * CELL_H + row) + x * CELL_W;
                for (int col = 0; col < CELL_W; ++col)
                    for (int k = 0; k < 3; ++k)
                        out[col][k] = cv::saturate_cast<uchar>(ink[k] * mask[col] / 255.0f);
            }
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

// Open the result in a popup window. Videos close when they end, images stay open
void show(const std::string& file, bool isVideo) {
    std::vector<std::string> args = {"ffplay", "-loglevel", "error", "-window_title", "asciplay"};
    if (isVideo) args.push_back("-autoexit");
    args.push_back(file);
    if (!run(args)) std::cerr << "Could not open ffplay. The file is saved.\n";
}

bool isImage(const fs::path& file) {
    std::string ext = file.extension().string();
    for (char& ch : ext) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".bmp" || ext == ".webp";
}

// Number of character columns and rows that keep the original shape
cv::Size gridFor(const cv::Mat& frame, int cols) {
    return {cols, std::max(1, cols * frame.rows * CELL_W / (frame.cols * CELL_H))};
}

int convertImage(const std::string& input, const std::string& output, int cols, bool bw) {
    const cv::Mat image = cv::imread(input, cv::IMREAD_COLOR);
    if (image.empty()) {
        std::cerr << "Cannot read image: " << input << '\n';
        return 1;
    }
    const cv::Size grid = gridFor(image, cols);
    cv::Mat canvas(grid.height * CELL_H, grid.width * CELL_W, CV_8UC3);
    Levels levels;
    renderFrame(image, canvas, buildGlyphs(), grid, bw, levels);
    if (!cv::imwrite(output, canvas)) {
        std::cerr << "Cannot create: " << output << '\n';
        return 1;
    }
    std::cout << "Saved: " << output << '\n';
    show(output, false);
    return 0;
}

int main(int argc, char** argv) {
    // --bw can be written anywhere; the other arguments are the file and columns
    bool bw = false;
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--bw") bw = true;
        else args.push_back(argv[i]);
    }
    if (args.empty()) {
        std::cout << "Usage: asciplay <video or image> [columns] [--bw]\n";
        return 1;
    }
    const std::string input = args[0];
    const fs::path in(input);
    const int cols = args.size() > 1 ? std::clamp(std::atoi(args[1].c_str()), 20, 400) : 160;
    // Output goes next to the input: exm.mp4 -> exmascii.mp4, exm.jpg -> exmascii.png
    const bool image = isImage(in);
    const std::string name = in.stem().string() + (bw ? "ascii_bw" : "ascii") + (image ? ".png" : ".mp4");
    const std::string output = (in.parent_path() / name).string();
    if (image) return convertImage(input, output, cols, bw);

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

    const cv::Size grid = gridFor(frame, cols);
    cv::Mat canvas(grid.height * CELL_H, grid.width * CELL_W, CV_8UC3);

    const std::string temp = output + ".tmp.mp4";
    cv::VideoWriter writer(temp, cv::VideoWriter::fourcc('m', 'p', '4', 'v'), fps, canvas.size());
    if (!writer.isOpened()) {
        std::cerr << "Cannot create: " << output << '\n';
        return 1;
    }

    const auto glyphs = buildGlyphs();
    long done = 0;
    Levels levels;
    do {
        renderFrame(frame, canvas, glyphs, grid, bw, levels);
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
    show(output, true);
}
