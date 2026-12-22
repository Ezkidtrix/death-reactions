#include "Geode/cocos/cocoa/CCObject.h"
#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include <Geode/cocos/CCDirector.h>
#include <VideoPlayer.hpp>

using namespace geode::prelude;

struct Settings {
  bool m_enabled = true;

  float m_scale = 1.5f;
  float m_volume = 1.5f;
};
static Settings settings;

class $modify(MyPlayLayer, PlayLayer) {
  struct Fields {
    videoplayer::VideoPlayer* m_video;
    PauseLayer* m_pauseLayer;
  };

  void destroyPlayer(PlayerObject* player, GameObject* object) {
    PlayLayer::destroyPlayer(player, object);
    if (!settings.m_enabled) return;

    int percent = this->getCurrentPercentInt();
    if (
      player && player->m_isDead && 
      player->isVanillaPlayer() && isPercent(percent)
    ) playVideo(percent);
  }

  void playVideo(int percent) {
    if (!settings.m_enabled) return;
    this->pauseGame(false);

    m_fields->m_video = videoplayer::VideoPlayer::create(
      Mod::get()->getResourcesDir() / getName(percent), false
    );
    if (!m_fields->m_video) return;

    auto scl = CCDirector::sharedDirector()->getWinSize();

    m_fields->m_video->setVolume(settings.m_volume);
    m_fields->m_video->setID("dr-video");
    m_fields->m_video->setZOrder(1000);
    
    m_fields->m_video->setContentSize({ scl.width, scl.height });
    m_fields->m_video->setScale(settings.m_scale);
    m_fields->m_video->setPosition({
      scl.width / 2,
      scl.height / 2
    });

    m_fields->m_pauseLayer = this->getParent()->getChildByType<PauseLayer*>(0);
    if (!m_fields->m_pauseLayer) return;

    m_fields->m_pauseLayer->addChild(m_fields->m_video, 1000);
  }

  void removeVideo() {
    auto pauseLayer = this->getParent()->getChildByType<PauseLayer*>(0);
    if (!pauseLayer) return;

    if (
      pauseLayer && this->m_isPaused && 
      m_fields->m_video && m_fields->m_video->isFinished()
    ) {
      pauseLayer->removeChild(m_fields->m_video);
      m_fields->m_video = nullptr;
    }
  }

  bool isPercent(int x) {
    return (
      x == 1 || x == 20 ||
      x == 45 || x == 55 ||
      x == 82 || x == 92
    );
  }

  std::string getName(int x) {
    std::vector<int> percents = {
      1, 45, 20, 92, 55, 82
    };
    std::vector<std::string> files = {
      "acheron-1%.mpg",
      "cycles-45%.mpg",
      "heliopolis-20%.mpg",
      "phobos-92%.mpg",
      "random-55%.mpg",
      "sakupen_circles-82%.mpg",
    };
    
    auto it = std::find(percents.begin(), percents.end(), x);

    if (it != percents.end()) {
      int i = std::distance(percents.begin(), it);
      return files[i];
    }

    return files[0];
  }
};

class $modify(MyPauseLayer, PauseLayer) {
  void customSetup() {
    PauseLayer::customSetup();
    this->schedule(schedule_selector(MyPauseLayer::checkVideo), 0.25f);

    this->addOnExitCallback([this]() {
      this->unschedule(schedule_selector(MyPauseLayer::checkVideo));
    });
  }

  void checkVideo(float dt) {
    if (!settings.m_enabled) return;

    auto baseLayer = PlayLayer::get();
    if (!baseLayer) return;

    auto playLayer = static_cast<MyPlayLayer*>(baseLayer);
    if (!playLayer) return;

    auto video = playLayer->m_fields->m_video;
    if (!video) return;

    if (
      playLayer->m_isPaused && 
      video && video->isFinished()
    ) playLayer->removeVideo();
  }
};

$on_mod(Loaded) {
  auto mod = Mod::get();
  settings.m_enabled = mod->getSettingValue<bool>("enable-mod");

  settings.m_scale = mod->getSettingValue<float>("scale");
  settings.m_volume = mod->getSettingValue<float>("volume");

  listenForSettingChanges<bool>("enable-mod", [](bool val) {
    settings.m_enabled = val;
  });

  listenForSettingChanges<float>("scale", [](float val) {
    settings.m_scale = val;
  });
  listenForSettingChanges<float>("volume", [](float val) {
    settings.m_volume = val;
  });
}