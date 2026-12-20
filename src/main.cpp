#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/binding/PauseLayer.hpp>

#include <Geode/cocos/CCDirector.h>
#include <VideoPlayer.hpp>

using namespace geode::prelude;

class $modify(MyPlayLayer, PlayLayer) {
  struct Fields {
    videoplayer::VideoPlayer* m_video;
    PauseLayer* pauseLayer;
  };

  void postUpdate(float dt) {
    PlayLayer::postUpdate(dt);

    if (!m_fields->pauseLayer || !m_fields->m_video) return;
    log::info("Video Done: {}", m_fields->m_video->isFinished());

    if (m_fields->m_video && m_fields->m_video->isFinished()) {
      m_fields->pauseLayer->removeChild(m_fields->m_video);
      m_fields->m_video = nullptr;
    }
  }

  void destroyPlayer(PlayerObject* player, GameObject* object) {
    PlayLayer::destroyPlayer(player, object);
    int percent = this->getCurrentPercentInt();

    if (player && player->m_isDead && player->isVanillaPlayer() && isPercent(percent)) {
      this->pauseGame(false);
      playVideo(percent);
    }
  }

  void playVideo(int percent) {
    auto* parent = this->getParent();

    m_fields->m_video = videoplayer::VideoPlayer::create(
      Mod::get()->getResourcesDir() / getName(percent), false
    );

    if (!m_fields->m_video) return;
    auto scl = CCDirector::sharedDirector()->getWinSize();

    m_fields->m_video->setVolume(1.5f);
    m_fields->m_video->setZOrder(1000);
    
    m_fields->m_video->setWidth(scl.width / 1.5f);
    m_fields->m_video->setPosition({
      scl.width / 2,
      scl.height / 2
    });

    m_fields->pauseLayer = this->getParent()->getChildByType<PauseLayer*>(0);
    if (!m_fields->pauseLayer) return;

    m_fields->pauseLayer->addChild(m_fields->m_video, 1000);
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
      1, 20, 45, 55, 82, 92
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
  void update(float dt) {
    PauseLayer::update(dt);

    auto originalLayer = PlayLayer::get();
    if (!originalLayer) return;
    
    auto playLayer = static_cast<MyPlayLayer*>(PlayLayer::get());
  }
};