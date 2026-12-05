#pragma once

#include <base/hash.h>
#include <base/process.h>
#include <ui/color_mixer.h>
#include <ui/image.h>
#include <ui/label.h>
#include <ui/painter.h>
#include <ui/view.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace pelliper::ui {

class AvatarView : public cutefish::ui::View
{
public:
    AvatarView()
    {
        m_label = addChild<cutefish::ui::Label>();
        m_label->setFontSize(13);
        m_label->setWeight(600);
        m_label->setTextAlignment(cutefish::ui::Label::TextAlignment::Center);
        m_label->setVerticallyCentered(true);
        m_label->setColor(cutefish::ui::ColorRecipe(cutefish::ui::Color::fromArgb(0xFFFFFFFF)));
    }

    ~AvatarView() override
    {
        if (!m_currentEmail.empty()) {
            auto& waiters = pendingWaiters();
            if (auto it = waiters.find(m_currentEmail); it != waiters.end()) {
                std::erase(it->second, this);
            }
        }
    }

    void setSender(const std::string& name, const std::string& email)
    {
        m_label->setText(extractInitials(name));
        m_bgColor = colorFromName(name);
        m_image = cutefish::ui::Image();
        m_label->setVisible(true);

        const std::string normEmail = normalizeEmail(email);
        if (!normEmail.empty()) {
            m_currentEmail = normEmail;
            auto& cache = imageCache();
            if (auto it = cache.find(normEmail); it != cache.end()) {
                m_image = it->second;
                m_label->setVisible(false);
            } else if (!missSet().contains(normEmail)) {
                fetchGravatar(normEmail);
            }
        }
        requestPaint();
    }

    cutefish::ui::SizeF sizeHint() const override { return {36.0, 36.0}; }

protected:
    void layout() override
    {
        m_label->setGeometry(localRect());
    }

    void paint(cutefish::ui::Painter& painter) override
    {
        if (!m_image.isNull()) {
            painter.save();
            painter.clipRoundedRect(localRect(), 18.0);
            painter.drawImage(m_image, localRect());
            painter.restore();
            return;
        }
        painter.fillEllipse(localRect(), m_bgColor);
        cutefish::ui::View::paint(painter);
    }

private:
    static std::unordered_map<std::string, cutefish::ui::Image>& imageCache()
    {
        static std::unordered_map<std::string, cutefish::ui::Image> s_cache;
        return s_cache;
    }

    static std::unordered_set<std::string>& missSet()
    {
        static std::unordered_set<std::string> s_misses;
        return s_misses;
    }

    static std::unordered_map<std::string, std::vector<AvatarView*>>& pendingWaiters()
    {
        static std::unordered_map<std::string, std::vector<AvatarView*>> s_waiters;
        return s_waiters;
    }

    static std::vector<std::unique_ptr<cutefish::base::Process>>& activeDownloads()
    {
        static std::vector<std::unique_ptr<cutefish::base::Process>> s_procs;
        return s_procs;
    }

    static std::string normalizeEmail(const std::string& raw)
    {
        std::string out;
        for (unsigned char ch : raw) {
            if (!std::isspace(ch)) {
                out.push_back(static_cast<char>(std::tolower(ch)));
            }
        }
        return out;
    }

    static std::string extractInitials(const std::string& raw)
    {
        std::string cleaned;
        for (unsigned char ch : raw) {
            if (ch != '"' && ch != '<' && ch != '>') {
                cleaned.push_back(static_cast<char>(ch));
            }
        }
        std::vector<std::string> parts;
        size_t pos = 0;
        while (pos < cleaned.size()) {
            while (pos < cleaned.size() && std::isspace(static_cast<unsigned char>(cleaned[pos]))) {
                ++pos;
            }
            const size_t start = pos;
            while (pos < cleaned.size() && !std::isspace(static_cast<unsigned char>(cleaned[pos]))) {
                ++pos;
            }
            if (pos > start) {
                parts.push_back(cleaned.substr(start, pos - start));
            }
        }
        if (parts.empty()) {
            return "?";
        }
        std::string out;
        out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(parts[0][0]))));
        if (parts.size() >= 2) {
            out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(parts[1][0]))));
        }
        return out;
    }

    static cutefish::ui::Color colorFromName(const std::string& s)
    {
        int32_t hash = 0;
        for (unsigned char ch : s) {
            hash = static_cast<int32_t>((static_cast<uint32_t>(hash) << 5) - static_cast<uint32_t>(hash) + ch);
        }
        const double hue = static_cast<double>(std::abs(hash) % 360) / 60.0;
        constexpr double sat = 0.55;
        constexpr double light = 0.42;
        const double c = (1.0 - std::abs(2.0 * light - 1.0)) * sat;
        const double x = c * (1.0 - std::abs(std::fmod(hue, 2.0) - 1.0));
        const double m = light - c / 2.0;
        double r = 0, g = 0, b = 0;
        if (hue < 1.0) { r = c; g = x; }
        else if (hue < 2.0) { r = x; g = c; }
        else if (hue < 3.0) { g = c; b = x; }
        else if (hue < 4.0) { g = x; b = c; }
        else if (hue < 5.0) { r = x; b = c; }
        else { r = c; b = x; }
        const uint32_t ri = static_cast<uint32_t>(std::round((r + m) * 255.0));
        const uint32_t gi = static_cast<uint32_t>(std::round((g + m) * 255.0));
        const uint32_t bi = static_cast<uint32_t>(std::round((b + m) * 255.0));
        return cutefish::ui::Color::fromArgb(0xFF000000u | (ri << 16) | (gi << 8) | bi);
    }

    void fetchGravatar(const std::string& normEmail)
    {
        auto& waiters = pendingWaiters();
        auto& list = waiters[normEmail];
        const bool alreadyFetching = !list.empty();
        list.push_back(this);
        if (alreadyFetching) {
            return;
        }

        const std::string hash = cutefish::base::CryptographicHash::hashHex(
            normEmail, cutefish::base::CryptographicHash::Algorithm::Sha256);

        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path cacheDir = "/tmp/pelliper-avatar-cache";
        fs::create_directories(cacheDir, ec);
        const std::string cachePath = (cacheDir / hash).string();

        if (fs::exists(cachePath, ec)) {
            auto img = cutefish::ui::Image::fromFile(cachePath);
            if (!img.isNull()) {
                imageCache()[normEmail] = img;
                for (AvatarView* v : waiters[normEmail]) {
                    if (v->m_currentEmail == normEmail) {
                        v->m_image = img;
                        v->m_label->setVisible(false);
                        v->requestPaint();
                    }
                }
                waiters.erase(normEmail);
                return;
            }
        }

        const std::string url = "https://www.gravatar.com/avatar/" + hash + "?d=404&s=72";
        auto proc = std::make_unique<cutefish::base::Process>();
        proc->onFinished = [normEmail, cachePath](int exitCode, bool crashed) {
            auto& w = pendingWaiters();
            auto listCopy = std::move(w[normEmail]);
            w.erase(normEmail);

            if (crashed || exitCode != 0) {
                missSet().insert(normEmail);
                return;
            }
            auto img = cutefish::ui::Image::fromFile(cachePath);
            if (img.isNull()) {
                missSet().insert(normEmail);
                return;
            }
            imageCache()[normEmail] = img;
            for (AvatarView* v : listCopy) {
                if (v->m_currentEmail == normEmail) {
                    v->m_image = img;
                    v->m_label->setVisible(false);
                    v->requestPaint();
                }
            }
        };
        if (proc->start("curl", {"-fsSL", "--max-time", "5", "-o", cachePath, url})) {
            activeDownloads().push_back(std::move(proc));
        } else {
            waiters.erase(normEmail);
        }
    }

    cutefish::ui::Label* m_label = nullptr;
    cutefish::ui::Color m_bgColor = cutefish::ui::Color::fromArgb(0xFF5A78A0);
    cutefish::ui::Image m_image;
    std::string m_currentEmail;
};

} // namespace pelliper::ui
