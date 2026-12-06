(() => {
  const I18N = {
    ru: {
      pageTitle: 'SSWI — Живые интерактивные сезоны для рабочего стола Wayland',
      'nav.about': 'О проекте',
      'nav.seasons': 'Сезоны',
      'nav.showcase': 'Видео и скрины',
      'nav.install': 'Установка',
      'nav.cta': 'Установить',
      'hero.eyebrow': 'C11 · Wayland & Hyprland · v0.1.0',
      'hero.title': 'Живая погода и сезоны прямо на вашем Wayland',
      'hero.subtitle':
        '<strong>SSWI (System Season Weather Interactive)</strong> — лёгкий нативный оверлей на языке <strong>C11</strong> для <strong>Hyprland</strong> и композиторов с <code>wlr-layer-shell</code>. Снегопады с сугробами на панели, снегоуборочный трактор, лепка снеговиков, фейерверки, сакура, бабочки и осенний дождь — с кэшем спрайтов и <strong>0.0% CPU</strong> на паузе.',
      'hero.install': 'Установить SSWI',
      'hero.watchVideo': 'Смотреть видео',
      'hero.github': 'GitHub',
      'stats.stackLabel': 'Стек',
      'stats.cpuLabel': 'В режиме паузы',
      'stats.seasonsLabel': 'Сезоны',
      'stats.seasonsValue': '4 интерактивных',
      'demo.weatherState': 'Зимний оверлей',
      'demo.weatherSub': 'Hyprland · wlr-layer-shell',
      'demo.seasonWinter': '❄️ Зима',
      'demo.seasonSpring': '🌸 Весна',
      'demo.seasonSummer': '☀️ Лето',
      'demo.seasonAutumn': '🍂 Осень',
      'features.kicker': 'Четыре интерактивных сезона',
      'features.title': 'Атмосфера для каждого времени года с живым откликом на панели',
      'features.lead':
        'Каждый сезон рендерится напрямую через Cairo в отдельном layer-shell окне на каждый монитор и управляется из системного трея или CLI.',
      'features.winterTitle': '❄️ Зима — сугробы, трактор, снеговики и салют',
      'features.winterText':
        '3-слойный снегопад накапливает физические сугробы с осыпанием (slump) прямо на нижней панели. Взмах мышью вверх поднимает снежный фонтан, протяжка сбоку лепит снеговика с шарфом и морковкой, снегоуборочный трактор сгребает завалы с дымом и фарой, а наряженные ёлки и 3D-ракеты фейерверков запускаются по клику или авто-спавну.',
      'features.wChip1': 'Трактор --tractor',
      'features.wChip2': 'Снеговики',
      'features.wChip3': 'Ёлки с подарками',
      'features.wChip4': '5 цветов салюта',
      'features.springTitle': '🌸 Весна — 3D-сакура',
      'features.springText':
        'Лепестки сакуры трёх глубин с переворотом в воздухе, мягкая подстилка на панели, весенний вихрь (--sweep), распускание цветов (--bloom) и фонтан лепестков взмахом мыши.',
      'features.summerTitle': '☀️ Лето — бабочки и светлячки',
      'features.summerText':
        'Луговой ковёр с клевером, ромашками, васильками и пушистыми одуванчиками, 4 вида 3D-бабочек, взлетающих от курсора, золотистая пыльца и 3 летние атмосферы.',
      'features.autumnTitle': '🍂 Осень — листья и дождь',
      'features.autumnText':
        'Листья клёна, дуба и берёзы с прожилками и 3D-кружением, 3 режима осеннего дождя со струями, брызгами и водяной рябью на панели, а также шквальный вихрь (--gust).',
      'features.perfTitle': '⚡ Нативный C11, VSync на каждый монитор и IPC CLI',
      'features.perfText':
        'Чистый C11 без сборщика мусора и интерпретаторов. Предварительное кэширование спрайтов (снежинки, трактор, дым, искры, крылья бабочек, светлячки, бесшовные тайлы), адаптивный VSync под 60 / 100 / 144 Hz, авто-скрытие при полноэкранных окнах через <code>hyprctl</code>, меню в системном трее (StatusNotifierItem) и мгновенное управление через UNIX-сокет <code>$XDG_RUNTIME_DIR/sswi.sock</code>.',
      'showcase.kicker': 'Демонстрация',
      'showcase.title': 'Зимний сезон в движении и детали интерфейса',
      'showcase.lead':
        'Посмотрите видеозапись реальной работы SSWI на Hyprland (60 FPS) и рассмотрите ключевые механики на скриншотах.',
      'video.title': 'SSWI — Зимний сезон (Winter Season)',
      'video.desc': 'Сугробы, взмахи мышью, снеговики, снегоуборочный трактор, ёлки, фейерверки и меню в трее',
      'video.c1': '☃️ Снеговики и снег · 00:04',
      'video.c2': '🎆 Фейерверк · 00:06',
      'video.c3': '🚜 Трактор · 00:15',
      'video.c4': '🎄 Ёлка · 00:26',
      'shots.s0Title': 'Рабочий стол, трактор и виджеты',
      'shots.s0Desc': 'Живой рабочий стол Hyprland: виджет погоды, часы Material 3, трактор со струёй снега и снеговик на сугробе.',
      'shots.s1Title': 'Салюты и авто-снеговики',
      'shots.s1Desc': '3D-ракеты взлетают по клику или через 15 секунд, рассыпаясь 5 цветами искр над снеговиками.',
      'shots.s2Title': 'Снегоуборочный трактор',
      'shots.s2Desc': 'Светящаяся фара, мигающий маячок, дым из трубы и физический выброс убранного снега.',
      'shots.s3Title': 'Системный трей и ёлка',
      'shots.s3Desc': 'Полное управление параметрами в StatusNotifierItem меню и наряженная ёлка с подарками на панели.',
      'dl.kicker': 'Быстрый старт на Linux',
      'dl.title': 'Установите за одну команду',
      'dl.text':
        'Скрипт <code>install.sh</code> сам проверит системные библиотеки, соберёт оптимизированный бинарник на C11 и настроит <code>systemd --user</code> сервис. Выберите ваш дистрибутив ниже, если хотите поставить зависимости заранее.',
      'dl.metaVer': 'Версия: v0.1.0',
      'dl.copyCta': 'Копировать команду установки',
      'dl.copied': 'Скопировано!',
      'dl.repoBtn': 'Открыть на GitHub',
      'dl.step1Title': 'Клонируйте и запустите install.sh',
      'dl.step1Text': '<code>git clone https://github.com/semyqofu/sswi.git && cd sswi && ./install.sh --enable-service</code>',
      'dl.step2Title': 'Добавьте правило в hyprland.conf',
      'dl.step2Text': 'Отключите анимацию слоя композитора: <code>layerrule = noanim, sswi-overlay</code> и бинды для трактора или салюта.',
      'dl.step3Title': 'Управляйте через трей или CLI',
      'dl.step3Text': 'Выбирайте сезон, плотность, высоту сугробов и вызывайте эффекты: <code>sswi --tractor</code>, <code>sswi --firework</code>, <code>sswi --season summer</code>.',
      'footer.repo': 'Репозиторий',
      'footer.releases': 'Релизы',
      'footer.license': 'Лицензия MIT',
    },
    en: {
      pageTitle: 'SSWI — Interactive Desktop Seasons Overlay for Wayland',
      'nav.about': 'Overview',
      'nav.seasons': 'Seasons',
      'nav.showcase': 'Video & Shots',
      'nav.install': 'Install',
      'nav.cta': 'Install',
      'hero.eyebrow': 'C11 · Wayland & Hyprland · v0.1.0',
      'hero.title': 'Living weather & seasons on your Wayland desktop',
      'hero.subtitle':
        '<strong>SSWI (System Season Weather Interactive)</strong> is a native <strong>C11</strong> overlay for <strong>Hyprland</strong> and <code>wlr-layer-shell</code> compositors. Interactive snowdrifts on your bar, snowplow tractor, snowmen, fireworks, sakura petals, butterflies, and autumn rain — sprite-cached and <strong>0.0% CPU</strong> when paused.',
      'hero.install': 'Install SSWI',
      'hero.watchVideo': 'Watch video',
      'hero.github': 'GitHub',
      'stats.stackLabel': 'Engine',
      'stats.cpuLabel': 'When paused',
      'stats.seasonsLabel': 'Seasons',
      'stats.seasonsValue': '4 interactive',
      'demo.weatherState': 'Winter overlay',
      'demo.weatherSub': 'Hyprland · wlr-layer-shell',
      'demo.seasonWinter': '❄️ Winter',
      'demo.seasonSpring': '🌸 Spring',
      'demo.seasonSummer': '☀️ Summer',
      'demo.seasonAutumn': '🍂 Autumn',
      'features.kicker': 'Four interactive seasons',
      'features.title': 'Every season alive on your panel with instant pointer physics',
      'features.lead':
        'Each season renders natively via Cairo in per-monitor layer-shell windows and is controlled from the system tray or IPC CLI.',
      'features.winterTitle': '❄️ Winter — snowdrifts, tractor, snowmen & fireworks',
      'features.winterText':
        '3-layer snowfall accumulates physical snowdrifts with natural slump directly on your bottom bar. Flick up to launch a snow fountain, drag sideways to roll a snowman, call the snowplow tractor with headlights and exhaust smoke, plant decorated Christmas trees, and launch 3D firework rockets.',
      'features.wChip1': 'Tractor --tractor',
      'features.wChip2': 'Snowmen',
      'features.wChip3': 'Trees & gifts',
      'features.wChip4': '5 firework colors',
      'features.springTitle': '🌸 Spring — 3D sakura petals',
      'features.springText':
        'Three depth layers of tumbling cherry blossom petals, soft bar petal beds, spring whirlwind (--sweep), blooming flowers (--bloom), and upward petal fountains.',
      'features.summerTitle': '☀️ Summer — butterflies & fireflies',
      'features.summerText':
        'Lush meadow bed with clover, daisies, cornflowers, and interactive dandelions, 4 species of 3D-flapping butterflies that react to your cursor, golden pollen, and 3 summer moods.',
      'features.autumnTitle': '🍂 Autumn — leaves & rain',
      'features.autumnText':
        'Maple, oak, and birch leaves with detailed veins, 3 autumn rain modes with 3D streaks, splashes, and bar water ripples, plus gusty autumn whirlwinds (--gust).',
      'features.perfTitle': '⚡ Native C11, per-monitor VSync & IPC CLI',
      'features.perfText':
        'Zero garbage collection or runtime bloat. Pre-cached sprites (snowflakes, tractor, smoke, sparks, butterfly wings, fireflies, seamless bed tiles), adaptive 60 / 100 / 144 Hz VSync, automatic fullscreen detection via <code>hyprctl</code>, StatusNotifierItem tray menu, and instant UNIX socket CLI at <code>$XDG_RUNTIME_DIR/sswi.sock</code>.',
      'showcase.kicker': 'Showcase',
      'showcase.title': 'Winter Season in motion & interface details',
      'showcase.lead':
        'Watch real 60 FPS footage captured on Hyprland and inspect the interactive winter mechanics and tray menu in full size.',
      'video.title': 'SSWI — Winter Season Showcase',
      'video.desc': 'Snowdrifts, mouse snow fountains, snowmen, snowplow tractor, Christmas tree, fireworks & tray menu',
      'video.c1': '☃️ Snowmen & snow · 00:04',
      'video.c2': '🎆 Fireworks · 00:06',
      'video.c3': '🚜 Snowplow · 00:15',
      'video.c4': '🎄 Tree · 00:26',
      'shots.s0Title': 'Desktop, Snowplow & Widgets',
      'shots.s0Desc': 'Live Hyprland desktop: weather pill, Material 3 clock, orange snowplow throwing snow plume, and snowman on drift.',
      'shots.s1Title': 'Fireworks & Auto-Snowmen',
      'shots.s1Desc': '3D rockets launch on click or after 15s, bursting into 5 shimmering colors above built snowmen.',
      'shots.s2Title': 'Animated Snowplow Tractor',
      'shots.s2Desc': 'Headlight beam, flashing beacon, exhaust smoke puffs, and physical snow plume ejection.',
      'shots.s3Title': 'System Tray & Christmas Tree',
      'shots.s3Desc': 'Full StatusNotifierItem control menu for every parameter and a decorated tree with gifts on the bar.',
      'dl.kicker': 'Quick Start on Linux',
      'dl.title': 'Install with a single command',
      'dl.text':
        'The <code>install.sh</code> script checks system libraries, builds an optimized C11 binary, and sets up the <code>systemd --user</code> service. Pick your distro below if you want to install packages upfront.',
      'dl.metaVer': 'Version: v0.1.0',
      'dl.copyCta': 'Copy install command',
      'dl.copied': 'Copied!',
      'dl.repoBtn': 'Open on GitHub',
      'dl.step1Title': 'Clone and run install.sh',
      'dl.step1Text': '<code>git clone https://github.com/semyqofu/sswi.git && cd sswi && ./install.sh --enable-service</code>',
      'dl.step2Title': 'Add rule to hyprland.conf',
      'dl.step2Text': 'Disable compositor layer animations: <code>layerrule = noanim, sswi-overlay</code> and bind keys for tractor or fireworks.',
      'dl.step3Title': 'Control via tray or CLI',
      'dl.step3Text': 'Switch seasons, particle density, snow height, or trigger effects: <code>sswi --tractor</code>, <code>sswi --firework</code>, <code>sswi --season summer</code>.',
      'footer.repo': 'Repository',
      'footer.releases': 'Releases',
      'footer.license': 'MIT License',
    },
  };

  const SEASON_CONFIG = {
    winter: {
      ru: {
        weatherState: 'Зимний оверлей',
        actions: [
          { action: 'tractor', label: '🚜 Трактор', cmd: 'sswi --tractor' },
          { action: 'snowman', label: '☃️ Снеговик', cmd: 'sswi --snowman' },
          { action: 'firework', label: '🎆 Салют', cmd: 'sswi --firework' },
        ],
      },
      en: {
        weatherState: 'Winter overlay',
        actions: [
          { action: 'tractor', label: '🚜 Tractor', cmd: 'sswi --tractor' },
          { action: 'snowman', label: '☃️ Snowman', cmd: 'sswi --snowman' },
          { action: 'firework', label: '🎆 Firework', cmd: 'sswi --firework' },
        ],
      },
    },
    spring: {
      ru: {
        weatherState: 'Весна · Сакура',
        actions: [
          { action: 'sweep', label: '🌸 Вихрь', cmd: 'sswi --sweep' },
          { action: 'bloom', label: '🌷 Цветы', cmd: 'sswi --bloom' },
          { action: 'fountain', label: '✨ Фонтан', cmd: 'sswi --fountain 3' },
        ],
      },
      en: {
        weatherState: 'Spring · Sakura',
        actions: [
          { action: 'sweep', label: '🌸 Whirlwind', cmd: 'sswi --sweep' },
          { action: 'bloom', label: '🌷 Bloom', cmd: 'sswi --bloom' },
          { action: 'fountain', label: '✨ Fountain', cmd: 'sswi --fountain 3' },
        ],
      },
    },
    summer: {
      ru: {
        weatherState: 'Лето · Светлячки',
        actions: [
          { action: 'swarm', label: '🦋 Стайка', cmd: 'sswi --swarm' },
          { action: 'bloom', label: '🌼 Одуванчики', cmd: 'sswi --bloom' },
          { action: 'night', label: '🌙 Тёплая ночь', cmd: 'sswi --summer-mode night' },
        ],
      },
      en: {
        weatherState: 'Summer · Fireflies',
        actions: [
          { action: 'swarm', label: '🦋 Swarm', cmd: 'sswi --swarm' },
          { action: 'bloom', label: '🌼 Dandelions', cmd: 'sswi --bloom' },
          { action: 'night', label: '🌙 Warm night', cmd: 'sswi --summer-mode night' },
        ],
      },
    },
    autumn: {
      ru: {
        weatherState: 'Осень · Листопад',
        actions: [
          { action: 'gust', label: '🍂 Шквал', cmd: 'sswi --gust' },
          { action: 'rain', label: '🌧️ Дождь', cmd: 'sswi --rain both' },
          { action: 'clear', label: '🧹 Очистить', cmd: 'sswi --clear' },
        ],
      },
      en: {
        weatherState: 'Autumn · Leaves',
        actions: [
          { action: 'gust', label: '🍂 Gust', cmd: 'sswi --gust' },
          { action: 'rain', label: '🌧️ Rain', cmd: 'sswi --rain both' },
          { action: 'clear', label: '🧹 Clear', cmd: 'sswi --clear' },
        ],
      },
    },
  };

  const DISTRO_COMMANDS = {
    arch: 'sudo pacman -S --needed base-devel pkgconf gtk3 gtk-layer-shell libayatana-appindicator cairo',
    debian: 'sudo apt update && sudo apt install -y build-essential pkg-config libgtk-3-dev libgtk-layer-shell-dev libayatana-appindicator3-dev libcairo2-dev',
    fedora: 'sudo dnf install -y gcc make pkgconf-pkg-config gtk3-devel gtk-layer-shell-devel libayatana-appindicator-gtk3-devel cairo-devel',
    opensuse: 'sudo zypper install -y gcc make pkg-config gtk3-devel gtk-layer-shell-devel libayatana-appindicator3-devel cairo-devel',
  };

  const SHOTS = [
    { src: 'assets/screenshots/screen-desktop.webp', titleKey: 'shots.s0Title', descKey: 'shots.s0Desc' },
    { src: 'assets/screenshots/screen-fireworks.webp', titleKey: 'shots.s1Title', descKey: 'shots.s1Desc' },
    { src: 'assets/screenshots/screen-tractor.webp', titleKey: 'shots.s2Title', descKey: 'shots.s2Desc' },
    { src: 'assets/screenshots/screen-tray.webp', titleKey: 'shots.s3Title', descKey: 'shots.s3Desc' },
  ];

  const reducedMotionQuery = window.matchMedia('(prefers-reduced-motion: reduce)');
  const lightMediaQuery = window.matchMedia('(prefers-color-scheme: light)');

  function detectSystemLang() {
    try {
      const saved = localStorage.getItem('sswi-lang');
      if (saved === 'ru' || saved === 'en') return saved;
    } catch (_) {
      // ignore storage errors
    }
    const langs = Array.isArray(navigator.languages) && navigator.languages.length
      ? navigator.languages
      : [navigator.language || 'en'];
    return langs.some((l) => String(l).toLowerCase().startsWith('ru')) ? 'ru' : 'en';
  }

  let currentLang = detectSystemLang();
  let activeSeason = 'winter';
  let activeShotIndex = 0;
  let snowEnabled = !reducedMotionQuery.matches;

  const langToggle = document.getElementById('langToggle');
  const langLabel = document.getElementById('langLabel');
  const themeToggle = document.getElementById('themeToggle');
  const snowToggle = document.getElementById('snowToggle');
  const snowCanvas = document.getElementById('snowCanvas');
  const stageCanvas = document.getElementById('stageCanvas');
  const demoCliCmd = document.getElementById('demoCliCmd');
  const demoActionButtons = [
    document.getElementById('actionPrimaryBtn'),
    document.getElementById('actionSecondaryBtn'),
    document.getElementById('actionTertiaryBtn'),
  ];

  const sswiVideo = document.getElementById('sswiVideo');
  const distroCmdEl = document.getElementById('distroCmd');
  const copyDistroBtn = document.getElementById('copyDistroBtn');
  const copyInstallBtn = document.getElementById('copyInstallBtn');
  const copyInstallLabel = document.getElementById('copyInstallLabel');

  const lightbox = document.getElementById('lightbox');
  const lightboxImg = document.getElementById('lightboxImg');
  const lightboxTitle = document.getElementById('lightboxTitle');
  const lightboxDesc = document.getElementById('lightboxDesc');
  const lightboxClose = document.getElementById('lightboxClose');
  const lightboxPrev = document.getElementById('lightboxPrev');
  const lightboxNext = document.getElementById('lightboxNext');

  /* ========================================================================
     1. Language & Theme Management
     ======================================================================== */
  function getActiveTheme() {
    const explicit = document.documentElement.getAttribute('data-theme');
    if (explicit === 'light' || explicit === 'dark') {
      return explicit;
    }
    return lightMediaQuery.matches ? 'light' : 'dark';
  }

  function applyLanguage(lang) {
    currentLang = lang;
    document.documentElement.lang = lang;
    const dict = I18N[lang];
    document.title = dict.pageTitle;
    langLabel.textContent = lang === 'ru' ? 'EN' : 'RU';

    document.querySelectorAll('[data-i18n]').forEach((el) => {
      const key = el.getAttribute('data-i18n');
      if (dict[key] !== undefined) {
        if (key === 'hero.subtitle' || key === 'features.perfText' || key === 'dl.text' || key.startsWith('dl.step')) {
          el.innerHTML = dict[key];
        } else {
          el.textContent = dict[key];
        }
      }
    });

    updateSeasonControls();
    if (lightbox.open) {
      renderLightbox(activeShotIndex);
    }
  }

  function updateSeasonControls() {
    const cfg = SEASON_CONFIG[activeSeason][currentLang];
    const weatherStateEl = document.querySelector('[data-i18n="demo.weatherState"]');
    if (weatherStateEl) {
      weatherStateEl.textContent = cfg.weatherState;
    }
    cfg.actions.forEach((item, idx) => {
      const btn = demoActionButtons[idx];
      if (btn) {
        btn.textContent = item.label;
        btn.setAttribute('data-action', item.action);
        btn.setAttribute('data-cmd', item.cmd);
      }
    });
  }

  langToggle.addEventListener('click', () => {
    const nextLang = currentLang === 'ru' ? 'en' : 'ru';
    try {
      localStorage.setItem('sswi-lang', nextLang);
    } catch (_) {
      // ignore storage errors
    }
    applyLanguage(nextLang);
  });

  themeToggle.addEventListener('click', () => {
    const nextTheme = getActiveTheme() === 'dark' ? 'light' : 'dark';
    document.documentElement.setAttribute('data-theme', nextTheme);
    try {
      localStorage.setItem('sswi-theme', nextTheme);
    } catch (_) {
      // ignore storage errors
    }
    buildSnowSprites();
  });

  lightMediaQuery.addEventListener('change', () => {
    if (!document.documentElement.getAttribute('data-theme')) {
      buildSnowSprites();
    }
  });

  try {
    const savedTheme = localStorage.getItem('sswi-theme');
    if (savedTheme === 'light' || savedTheme === 'dark') {
      document.documentElement.setAttribute('data-theme', savedTheme);
    }
  } catch (_) {
    // ignore storage errors
  }

  applyLanguage(currentLang);

  /* ========================================================================
     2. Full-Screen 3-Layer Cached-Sprite Snowfall (SSWI Style)
     ======================================================================== */
  const snowCtx = snowCanvas.getContext('2d');
  const snowSprites = [];
  let flakes = [];
  let pointerWind = 0;
  let targetWind = 0;
  let lastSnowTime = performance.now();

  function buildSnowSprites() {
    snowSprites.length = 0;
    const isLight = getActiveTheme() === 'light';
    const sizes = [6, 10, 16];
    sizes.forEach((size) => {
      const c = document.createElement('canvas');
      c.width = size * 2;
      c.height = size * 2;
      const g = c.getContext('2d');
      const r = size;
      const grad = g.createRadialGradient(r, r, 0, r, r, r);
      if (isLight) {
        grad.addColorStop(0, 'rgba(130, 195, 245, 0.95)');
        grad.addColorStop(0.5, 'rgba(165, 215, 255, 0.55)');
        grad.addColorStop(1, 'rgba(165, 215, 255, 0)');
      } else {
        grad.addColorStop(0, 'rgba(255, 255, 255, 0.98)');
        grad.addColorStop(0.45, 'rgba(220, 240, 255, 0.65)');
        grad.addColorStop(1, 'rgba(220, 240, 255, 0)');
      }
      g.fillStyle = grad;
      g.beginPath();
      g.arc(r, r, r, 0, Math.PI * 2);
      g.fill();
      snowSprites.push(c);
    });
  }

  function resizeSnowCanvas() {
    const dpr = Math.min(window.devicePixelRatio || 1, 2);
    const w = window.innerWidth;
    const h = window.innerHeight;
    snowCanvas.width = Math.floor(w * dpr);
    snowCanvas.height = Math.floor(h * dpr);
    snowCtx.setTransform(dpr, 0, 0, dpr, 0, 0);

    const targetCount = Math.min(110, Math.max(45, Math.floor((w * h) / 17000)));
    while (flakes.length < targetCount) {
      flakes.push(createFlake(w, h, true));
    }
    if (flakes.length > targetCount) {
      flakes.length = targetCount;
    }
  }

  function createFlake(w, h, randomY) {
    const layer = Math.random() < 0.45 ? 0 : Math.random() < 0.72 ? 1 : 2;
    return {
      x: Math.random() * w,
      y: randomY ? Math.random() * h : -18,
      layer,
      speedY: [26, 46, 72][layer] * (0.85 + Math.random() * 0.3),
      phase: Math.random() * Math.PI * 2,
      swayAmp: [10, 18, 26][layer],
      swayFreq: 0.7 + Math.random() * 0.8,
      alpha: [0.42, 0.68, 0.92][layer],
      scale: [0.65, 0.85, 1.05][layer],
    };
  }

  function renderSnow(now) {
    const dt = Math.min(0.05, (now - lastSnowTime) / 1000);
    lastSnowTime = now;

    if (snowEnabled) {
      const w = window.innerWidth;
      const h = window.innerHeight;
      pointerWind += (targetWind - pointerWind) * 0.04;
      snowCtx.clearRect(0, 0, w, h);

      for (let i = 0; i < flakes.length; i++) {
        const f = flakes[i];
        f.phase += f.swayFreq * dt;
        f.y += f.speedY * dt;
        f.x += (Math.sin(f.phase) * f.swayAmp + pointerWind * (f.layer + 1) * 18) * dt;

        if (f.y > h + 20) {
          flakes[i] = createFlake(w, h, false);
          continue;
        }
        if (f.x < -20) f.x = w + 16;
        if (f.x > w + 20) f.x = -16;

        const sprite = snowSprites[f.layer];
        const drawSize = sprite.width * f.scale;
        snowCtx.globalAlpha = f.alpha;
        snowCtx.drawImage(sprite, f.x - drawSize * 0.5, f.y - drawSize * 0.5, drawSize, drawSize);
      }
      snowCtx.globalAlpha = 1;
    }

    requestAnimationFrame(renderSnow);
  }

  window.addEventListener('pointermove', (e) => {
    const normX = (e.clientX / Math.max(1, window.innerWidth)) * 2 - 1;
    targetWind = normX * 1.4;
  }, { passive: true });

  snowToggle.addEventListener('click', () => {
    snowEnabled = !snowEnabled;
    snowToggle.classList.toggle('is-active', snowEnabled);
    snowToggle.setAttribute('aria-pressed', String(snowEnabled));
    snowCanvas.classList.toggle('is-hidden', !snowEnabled);
  });

  if (!snowEnabled) {
    snowToggle.classList.remove('is-active');
    snowToggle.setAttribute('aria-pressed', 'false');
    snowCanvas.classList.add('is-hidden');
  }

  buildSnowSprites();
  resizeSnowCanvas();
  window.addEventListener('resize', resizeSnowCanvas);
  requestAnimationFrame(renderSnow);

  /* ========================================================================
     3. Interactive Mini-Desktop Stage Canvas (All 4 Seasons!)
     ======================================================================== */
  const sCtx = stageCanvas.getContext('2d');
  const W = stageCanvas.width;
  const H = stageCanvas.height;
  const GROUND_Y = H - 26;

  let stageParticles = [];
  let stageSparks = [];
  let stageSmoke = [];
  let stageSnowmen = [{ x: 148, scale: 1.0, hat: '#2c9ce0', dir: 1, born: performance.now() - 2000 }];
  let stageFlowers = [];
  let tractor = { active: false, x: -90, wheelRot: 0, phase: 0 };
  let stageRain = false;
  let stageNight = false;
  let stageWindBurst = 0;

  function seedStageParticles() {
    stageParticles = [];
    for (let i = 0; i < 42; i++) {
      stageParticles.push({
        x: Math.random() * W,
        y: Math.random() * GROUND_Y,
        vx: (Math.random() - 0.5) * 20,
        vy: 18 + Math.random() * 28,
        size: 2 + Math.random() * 3.5,
        phase: Math.random() * Math.PI * 2,
        hue: Math.random(),
      });
    }
  }

  function triggerStageAction(action) {
    if (action === 'tractor') {
      tractor = { active: true, x: -95, wheelRot: 0, phase: 0 };
    } else if (action === 'snowman') {
      const colors = ['#2c9ce0', '#e87a24', '#18c996', '#b86bff'];
      if (stageSnowmen.length >= 4) stageSnowmen.shift();
      stageSnowmen.push({
        x: 68 + Math.random() * (W - 136),
        scale: 0.82 + Math.random() * 0.34,
        hat: colors[stageSnowmen.length % colors.length],
        dir: Math.random() > 0.45 ? 1 : -1,
        born: performance.now(),
      });
    } else if (action === 'firework') {
      const fx = 80 + Math.random() * (W - 160);
      const fy = 44 + Math.random() * 75;
      const palette = ['#ffd17d', '#67c7ff', '#ff7b7b', '#7affb2', '#e79eff'];
      const color = palette[Math.floor(Math.random() * palette.length)];
      for (let i = 0; i < 34; i++) {
        const ang = (Math.PI * 2 * i) / 34 + (Math.random() - 0.5) * 0.15;
        const spd = 45 + Math.random() * 85;
        stageSparks.push({
          x: fx,
          y: fy,
          vx: Math.cos(ang) * spd,
          vy: Math.sin(ang) * spd,
          life: 1.0,
          color,
        });
      }
    } else if (action === 'sweep' || action === 'gust' || action === 'fountain') {
      stageWindBurst = 1.6;
      stageParticles.forEach((p) => {
        p.vy = -65 - Math.random() * 80;
        p.vx = 90 + Math.random() * 70;
      });
    } else if (action === 'bloom') {
      stageFlowers = [];
      for (let i = 0; i < 7; i++) {
        stageFlowers.push({
          x: 34 + i * 60 + (Math.random() - 0.5) * 18,
          color: activeSeason === 'spring' ? '#ff9ec7' : ['#ffd17d', '#ffffff', '#67c7ff'][i % 3],
        });
      }
    } else if (action === 'swarm') {
      for (let i = 0; i < 10; i++) {
        stageParticles.push({
          x: Math.random() * W,
          y: 40 + Math.random() * (GROUND_Y - 60),
          vx: (Math.random() - 0.5) * 40,
          vy: (Math.random() - 0.5) * 30,
          size: 3.2,
          phase: Math.random() * Math.PI * 2,
          hue: Math.random(),
        });
      }
      if (stageParticles.length > 65) stageParticles.splice(0, stageParticles.length - 65);
    } else if (action === 'night') {
      stageNight = !stageNight;
    } else if (action === 'rain') {
      stageRain = !stageRain;
    } else if (action === 'clear') {
      stageSnowmen = [];
      stageFlowers = [];
      stageRain = false;
      stageSparks = [];
      stageSmoke = [];
    }
  }

  function drawShadedBall(ctx, cx, cy, r, alpha) {
    if (r <= 0.4 || alpha <= 0.01) return;
    const grad = ctx.createRadialGradient(cx - r * 0.35, cy - r * 0.35, r * 0.08, cx, cy, r);
    grad.addColorStop(0, `rgba(255, 255, 255, ${0.99 * alpha})`);
    grad.addColorStop(0.72, `rgba(235, 245, 255, ${0.96 * alpha})`);
    grad.addColorStop(1, `rgba(196, 220, 245, ${0.93 * alpha})`);
    ctx.fillStyle = grad;
    ctx.beginPath();
    ctx.arc(cx, cy, r, 0, Math.PI * 2);
    ctx.fill();
    ctx.strokeStyle = `rgba(175, 206, 238, ${0.65 * alpha})`;
    ctx.lineWidth = 1;
    ctx.stroke();
  }

  function drawStageSnowman(sm, now) {
    const bp = Math.min(1, Math.max(0.05, (now - sm.born) / 550));
    const pop = bp >= 1 ? 1 : 1 - Math.pow(1 - bp, 3);
    const s = sm.scale;
    const br = 9.5 * s * pop;
    const mr = 7.0 * s * pop;
    const hr = 5.2 * s * pop;

    const wobble = Math.sin(now * 0.0022 + sm.x) * 0.9;
    const bx = sm.x;
    const by = GROUND_Y - br + 1.5;
    const mx = bx + wobble * 0.5;
    const my = by - (br + mr - 2.2);
    const hx = bx + wobble;
    const hy = my - (mr + hr - 2.0);
    const dir = sm.dir || 1;

    // Ground contact shadow
    sCtx.save();
    sCtx.translate(bx, GROUND_Y + 1);
    sCtx.scale(1, 0.3);
    sCtx.fillStyle = 'rgba(70, 95, 130, 0.38)';
    sCtx.beginPath();
    sCtx.arc(0, 0, br * 1.1, 0, Math.PI * 2);
    sCtx.fill();
    sCtx.restore();

    // Base & Middle snowballs
    drawShadedBall(sCtx, bx, by, br, 1);
    drawShadedBall(sCtx, mx, my, mr, 1);

    // Coal buttons & wooden twig arms
    sCtx.fillStyle = '#252830';
    sCtx.beginPath();
    sCtx.arc(mx, my - mr * 0.22, 1.15 * s, 0, Math.PI * 2);
    sCtx.arc(mx, my + mr * 0.35, 1.15 * s, 0, Math.PI * 2);
    sCtx.fill();

    sCtx.strokeStyle = '#6b4226';
    sCtx.lineWidth = Math.max(1.1, 1.3 * s);
    sCtx.lineCap = 'round';
    sCtx.beginPath();
    sCtx.moveTo(mx - mr * 0.78, my);
    sCtx.lineTo(mx - mr * 1.65, my - 4.8 * s);
    sCtx.lineTo(mx - mr * 1.35, my - 7.5 * s);
    sCtx.moveTo(mx + mr * 0.78, my);
    sCtx.lineTo(mx + mr * 1.65, my - 4.8 * s);
    sCtx.lineTo(mx + mr * 1.35, my - 7.5 * s);
    sCtx.stroke();

    // Cozy scarf & fluttering tail
    sCtx.fillStyle = sm.hat;
    sCtx.fillRect(mx - mr * 0.85, my - mr - 1.2 * s, mr * 1.7, 3.4 * s);
    sCtx.strokeStyle = sm.hat;
    sCtx.lineWidth = 2.6 * s;
    sCtx.beginPath();
    const tailX = mx + (dir > 0 ? -mr * 0.5 : mr * 0.5);
    sCtx.moveTo(tailX, my - mr + 1);
    sCtx.lineTo(tailX + Math.sin(now * 0.004 + sm.x) * 2.2, my - mr + mr * 1.25);
    sCtx.stroke();

    // Head snowball
    drawShadedBall(sCtx, hx, hy, hr, 1);

    // Eyes with specular catchlight
    const eye1X = hx + (dir > 0 ? -0.8 : -2.2) * s;
    const eye2X = hx + (dir > 0 ? 2.2 : 0.8) * s;
    const eyeY = hy - 1.0 * s;
    sCtx.fillStyle = '#1f222a';
    sCtx.beginPath();
    sCtx.arc(eye1X, eyeY, 1.05 * s, 0, Math.PI * 2);
    sCtx.arc(eye2X, eyeY, 1.05 * s, 0, Math.PI * 2);
    sCtx.fill();
    sCtx.fillStyle = '#ffffff';
    sCtx.beginPath();
    sCtx.arc(eye1X - 0.3 * s, eyeY - 0.3 * s, 0.38 * s, 0, Math.PI * 2);
    sCtx.arc(eye2X - 0.3 * s, eyeY - 0.3 * s, 0.38 * s, 0, Math.PI * 2);
    sCtx.fill();

    // Carrot nose
    sCtx.fillStyle = '#f97316';
    sCtx.beginPath();
    sCtx.moveTo(hx + dir * hr * 0.3, hy + 0.1 * s);
    sCtx.lineTo(hx + dir * (hr + 4.4 * s), hy + 0.9 * s);
    sCtx.lineTo(hx + dir * hr * 0.3, hy + 1.8 * s);
    sCtx.closePath();
    sCtx.fill();

    // 3-dot pebble smile
    sCtx.fillStyle = '#2e313a';
    sCtx.beginPath();
    sCtx.arc(hx - 1.4 * s, hy + 2.3 * s, 0.55 * s, 0, Math.PI * 2);
    sCtx.arc(hx, hy + 2.7 * s, 0.55 * s, 0, Math.PI * 2);
    sCtx.arc(hx + 1.4 * s, hy + 2.3 * s, 0.55 * s, 0, Math.PI * 2);
    sCtx.fill();

    // Beanie hat + fluffy white trim + pom-pom
    sCtx.fillStyle = sm.hat;
    sCtx.beginPath();
    sCtx.arc(hx, hy - hr - 0.6 * s, hr * 0.82, Math.PI, Math.PI * 2);
    sCtx.fill();
    sCtx.fillStyle = '#f8fafc';
    sCtx.fillRect(hx - hr * 0.95, hy - hr - 1.2 * s, hr * 1.9, 2.2 * s);
    sCtx.beginPath();
    sCtx.arc(hx, hy - hr - hr * 0.82 - 1.0 * s, 2.0 * s, 0, Math.PI * 2);
    sCtx.fill();
  }

  function drawTractorWheel(ctx, cx, cy, r, rot) {
    ctx.save();
    ctx.translate(cx, cy);
    ctx.rotate(rot);

    // Rubber tire
    ctx.fillStyle = '#1d1f24';
    ctx.beginPath();
    ctx.arc(0, 0, r, 0, Math.PI * 2);
    ctx.fill();

    // Tire tread lugs
    ctx.fillStyle = '#111317';
    for (let i = 0; i < 8; i++) {
      const a = (Math.PI * 2 * i) / 8;
      ctx.save();
      ctx.rotate(a);
      ctx.fillRect(r - 2.1, -1.3, 2.3, 2.6);
      ctx.restore();
    }

    // Golden-yellow rim
    ctx.fillStyle = '#f5c427';
    ctx.beginPath();
    ctx.arc(0, 0, r * 0.56, 0, Math.PI * 2);
    ctx.fill();

    // Hub bolts
    ctx.fillStyle = '#32363f';
    ctx.beginPath();
    ctx.arc(0, 0, r * 0.22, 0, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = '#d1d5db';
    for (let i = 0; i < 4; i++) {
      const a = (Math.PI * 2 * i) / 4;
      ctx.beginPath();
      ctx.arc(Math.cos(a) * r * 0.37, Math.sin(a) * r * 0.37, r * 0.08, 0, Math.PI * 2);
      ctx.fill();
    }

    ctx.restore();
  }

  function drawStageTractor(now) {
    const scale = 0.64;
    const bob = Math.sin(tractor.phase * 28) * 0.5;
    const baseY = GROUND_Y + 1;

    sCtx.save();
    sCtx.translate(tractor.x, baseY - 50 * scale);
    sCtx.scale(scale, scale);

    // 0. Ground contact shadow
    sCtx.save();
    sCtx.translate(56, 50);
    sCtx.scale(1, 0.14);
    const shGrad = sCtx.createRadialGradient(0, 0, 8, 0, 0, 56);
    shGrad.addColorStop(0, 'rgba(15, 25, 42, 0.45)');
    shGrad.addColorStop(1, 'rgba(15, 25, 42, 0)');
    sCtx.fillStyle = shGrad;
    sCtx.beginPath();
    sCtx.arc(0, 0, 56, 0, Math.PI * 2);
    sCtx.fill();
    sCtx.restore();

    sCtx.save();
    sCtx.translate(0, bob);

    // 1. Volumetric headlight beam
    const beamGrad = sCtx.createLinearGradient(76, 23, 168, 44);
    beamGrad.addColorStop(0, 'rgba(255, 245, 175, 0.36)');
    beamGrad.addColorStop(0.5, 'rgba(255, 240, 150, 0.14)');
    beamGrad.addColorStop(1, 'rgba(255, 240, 150, 0)');
    sCtx.fillStyle = beamGrad;
    sCtx.beginPath();
    sCtx.moveTo(76, 22);
    sCtx.lineTo(168, 12);
    sCtx.lineTo(168, 52);
    sCtx.lineTo(76, 26);
    sCtx.closePath();
    sCtx.fill();

    // 2. Heavy iron chassis & boarding steps
    sCtx.fillStyle = '#24262e';
    sCtx.fillRect(13, 30, 65, 9);
    sCtx.fillStyle = '#383b45';
    sCtx.fillRect(39, 35, 14, 10);
    sCtx.fillStyle = '#adb5c2';
    sCtx.fillRect(40.5, 38, 11, 1.5);
    sCtx.fillRect(40.5, 42, 11, 1.5);

    // 3. Push arm & chrome hydraulic cylinder
    sCtx.strokeStyle = '#2d3038';
    sCtx.lineWidth = 4.2;
    sCtx.lineCap = 'round';
    sCtx.beginPath();
    sCtx.moveTo(58, 37);
    sCtx.lineTo(92, 42.5);
    sCtx.stroke();
    sCtx.strokeStyle = '#dbe4ee';
    sCtx.lineWidth = 2;
    sCtx.beginPath();
    sCtx.moveTo(77, 31);
    sCtx.lineTo(90, 34);
    sCtx.stroke();

    // 4. Chrome vertical exhaust stack
    const exhGrad = sCtx.createLinearGradient(49.5, 0, 53.5, 0);
    exhGrad.addColorStop(0, '#444852');
    exhGrad.addColorStop(0.45, '#e6ecf5');
    exhGrad.addColorStop(1, '#555964');
    sCtx.fillStyle = exhGrad;
    sCtx.fillRect(50, 2.5, 3, 17);
    sCtx.fillStyle = '#343840';
    sCtx.fillRect(49.3, 11.5, 4.4, 6.5);
    // Jiggling exhaust flapper
    sCtx.save();
    sCtx.translate(50, 2.5);
    sCtx.rotate(-0.4 - 0.22 * Math.abs(Math.sin(tractor.phase * 22)));
    sCtx.fillStyle = '#3d414a';
    sCtx.fillRect(-1, -1, 5.2, 1.4);
    sCtx.restore();

    // 5. Engine hood + grille + headlight
    const hoodGrad = sCtx.createLinearGradient(44, 17, 44, 34);
    hoodGrad.addColorStop(0, '#ff752e');
    hoodGrad.addColorStop(0.45, '#f04f1a');
    hoodGrad.addColorStop(1, '#b32e0f');
    sCtx.fillStyle = hoodGrad;
    sCtx.beginPath();
    sCtx.moveTo(43, 17.5);
    sCtx.lineTo(71, 19.2);
    sCtx.quadraticCurveTo(77, 20, 77.4, 26.5);
    sCtx.lineTo(76.2, 33.5);
    sCtx.lineTo(43, 33.5);
    sCtx.closePath();
    sCtx.fill();
    sCtx.strokeStyle = '#8f240a';
    sCtx.lineWidth = 1;
    sCtx.stroke();

    // Grille & headlight
    sCtx.fillStyle = '#1f2126';
    sCtx.fillRect(72.2, 24.5, 4.6, 8.2);
    sCtx.fillStyle = '#cbd5e1';
    sCtx.fillRect(73.2, 26.5, 3.2, 1);
    sCtx.fillRect(73.0, 29.2, 3.2, 1);
    sCtx.fillStyle = '#2d3038';
    sCtx.beginPath();
    sCtx.arc(75.5, 22.6, 2.8, 0, Math.PI * 2);
    sCtx.fill();
    sCtx.fillStyle = '#fff58c';
    sCtx.beginPath();
    sCtx.arc(75.9, 22.6, 2.0, 0, Math.PI * 2);
    sCtx.fill();

    // 6. Panoramic cab, driver, roof snow & strobe beacon
    const cabGrad = sCtx.createLinearGradient(14, 8, 14, 33);
    cabGrad.addColorStop(0, '#f0571e');
    cabGrad.addColorStop(1, '#c2330f');
    sCtx.fillStyle = cabGrad;
    sCtx.beginPath();
    sCtx.moveTo(14, 32.5);
    sCtx.lineTo(16.5, 8.5);
    sCtx.lineTo(43, 8.5);
    sCtx.lineTo(46.2, 18);
    sCtx.lineTo(45, 32.5);
    sCtx.closePath();
    sCtx.fill();

    // Glass window
    const glassGrad = sCtx.createLinearGradient(18, 10.5, 42, 28);
    glassGrad.addColorStop(0, 'rgba(158, 219, 249, 0.9)');
    glassGrad.addColorStop(1, 'rgba(77, 136, 188, 0.85)');
    sCtx.fillStyle = glassGrad;
    sCtx.beginPath();
    sCtx.moveTo(19, 26.5);
    sCtx.lineTo(19.8, 10.8);
    sCtx.lineTo(41.2, 10.8);
    sCtx.lineTo(43.8, 18.5);
    sCtx.lineTo(42.8, 26.5);
    sCtx.closePath();
    sCtx.fill();
    sCtx.strokeStyle = '#242832';
    sCtx.lineWidth = 1.2;
    sCtx.stroke();

    // Driver silhouette & Santa beanie inside cab
    sCtx.fillStyle = '#293d5c';
    sCtx.beginPath();
    sCtx.arc(27.5, 25.5, 4.8, Math.PI, Math.PI * 2);
    sCtx.fill();
    sCtx.fillStyle = '#ebc2a3';
    sCtx.beginPath();
    sCtx.arc(28.2, 18, 3.2, 0, Math.PI * 2);
    sCtx.fill();
    sCtx.fillStyle = '#e02924';
    sCtx.beginPath();
    sCtx.arc(28.0, 17.2, 3.5, Math.PI, Math.PI * 2);
    sCtx.fill();
    sCtx.fillStyle = '#ffffff';
    sCtx.fillRect(24.5, 16.3, 7, 1.3);
    sCtx.beginPath();
    sCtx.arc(27.6, 13.4, 1.4, 0, Math.PI * 2);
    sCtx.fill();

    // Cab divider & frosted roof with snow cap
    sCtx.fillStyle = '#292b35';
    sCtx.fillRect(30.2, 10.8, 1.6, 15.8);
    sCtx.fillStyle = '#e1e8f2';
    sCtx.beginPath();
    sCtx.moveTo(13, 9);
    sCtx.lineTo(15, 6.2);
    sCtx.lineTo(45.5, 6.2);
    sCtx.lineTo(47, 9);
    sCtx.closePath();
    sCtx.fill();
    sCtx.fillStyle = '#fcfdff';
    sCtx.beginPath();
    sCtx.moveTo(14.2, 6.5);
    sCtx.quadraticCurveTo(28, 3.2, 45.2, 6.5);
    sCtx.closePath();
    sCtx.fill();

    // Rear taillight & amber strobe beacon
    sCtx.fillStyle = '#e61f1a';
    sCtx.fillRect(12.6, 27.5, 2.2, 4.2);

    const strobe = (Math.sin(tractor.phase * 15) + 1) * 0.5;
    const beaconGlow = sCtx.createRadialGradient(29.5, 2.6, 1, 29.5, 2.6, 13);
    beaconGlow.addColorStop(0, `rgba(255, 217, 40, ${0.72 * strobe})`);
    beaconGlow.addColorStop(0.5, `rgba(255, 166, 15, ${0.28 * strobe})`);
    beaconGlow.addColorStop(1, 'rgba(255, 150, 0, 0)');
    sCtx.fillStyle = beaconGlow;
    sCtx.beginPath();
    sCtx.arc(29.5, 2.6, 13, 0, Math.PI * 2);
    sCtx.fill();
    sCtx.fillStyle = '#26282e';
    sCtx.fillRect(26.5, 4.2, 6, 2);
    sCtx.fillStyle = `rgba(255, 173, 12, ${0.75 + 0.25 * strobe})`;
    sCtx.beginPath();
    sCtx.arc(29.5, 4.2, 3.0, Math.PI, Math.PI * 2);
    sCtx.fill();

    // Rear mudguard
    sCtx.strokeStyle = '#22242b';
    sCtx.lineWidth = 4;
    sCtx.beginPath();
    sCtx.arc(24, 35, 16.5, Math.PI * 0.92, Math.PI * 1.66);
    sCtx.stroke();

    // 7. Curved snowplow blade + hazard stripes + marker pole + curled snow wave
    sCtx.strokeStyle = '#f27314';
    sCtx.lineWidth = 1.5;
    sCtx.beginPath();
    sCtx.moveTo(93.5, 22);
    sCtx.lineTo(94.5, 12);
    sCtx.stroke();
    sCtx.fillStyle = '#ffb81f';
    sCtx.beginPath();
    sCtx.arc(94.5, 11.5, 1.8, 0, Math.PI * 2);
    sCtx.fill();

    const bladeGrad = sCtx.createLinearGradient(86, 20, 102, 48);
    bladeGrad.addColorStop(0, '#ff8f1f');
    bladeGrad.addColorStop(0.55, '#f25c14');
    bladeGrad.addColorStop(1, '#ad330a');
    sCtx.fillStyle = bladeGrad;
    sCtx.beginPath();
    sCtx.moveTo(91.5, 21.5);
    sCtx.quadraticCurveTo(97.5, 21.5, 96.2, 24.5);
    sCtx.quadraticCurveTo(92.5, 36, 103.5, 45.8);
    sCtx.lineTo(103.2, 49);
    sCtx.lineTo(88.2, 49);
    sCtx.quadraticCurveTo(85, 37, 91.5, 21.5);
    sCtx.closePath();
    sCtx.fill();

    // Hazard stripe band on top of plow
    sCtx.save();
    sCtx.clip();
    sCtx.fillStyle = '#fad61a';
    sCtx.fillRect(84, 20, 14, 7.2);
    sCtx.fillStyle = '#1f1f24';
    for (let sx = 82; sx <= 98; sx += 5) {
      sCtx.beginPath();
      sCtx.moveTo(sx, 20);
      sCtx.lineTo(sx + 2.5, 20);
      sCtx.lineTo(sx - 1.5, 27.2);
      sCtx.lineTo(sx - 4.0, 27.2);
      sCtx.closePath();
      sCtx.fill();
    }
    sCtx.restore();

    sCtx.fillStyle = '#3d4757';
    sCtx.fillRect(88, 46.4, 15.6, 2.8);

    // Curled snow wave ahead of plow
    sCtx.fillStyle = 'rgba(242, 248, 255, 0.95)';
    sCtx.beginPath();
    sCtx.moveTo(94.5, 31);
    sCtx.quadraticCurveTo(101.5, 33, 105.5, 42.5);
    sCtx.quadraticCurveTo(107, 47.5, 103, 49.2);
    sCtx.lineTo(96.5, 49.2);
    sCtx.quadraticCurveTo(93.5, 40, 94.5, 31);
    sCtx.closePath();
    sCtx.fill();

    sCtx.restore(); // end bob

    // 8. Rotating rear & front wheels
    drawTractorWheel(sCtx, 24, 35, 15.5, tractor.wheelRot);
    drawTractorWheel(sCtx, 66, 40, 11.0, tractor.wheelRot * 1.45);

    sCtx.restore();
  }

  let lastStageTime = performance.now();
  function renderStage(now) {
    const dt = Math.min(0.05, (now - lastStageTime) / 1000);
    lastStageTime = now;

    sCtx.clearRect(0, 0, W, H);
    if (activeSeason === 'summer' && stageNight) {
      sCtx.fillStyle = 'rgba(7, 14, 24, 0.55)';
      sCtx.fillRect(0, 0, W, H);
    }

    if (stageWindBurst > 0) stageWindBurst = Math.max(0, stageWindBurst - dt);

    // Draw ground bed (snowdrifts, petals, grass, or leaves)
    if (activeSeason === 'winter') {
      sCtx.fillStyle = 'rgba(244, 249, 255, 0.94)';
      sCtx.beginPath();
      sCtx.moveTo(0, GROUND_Y + 4);
      for (let x = 0; x <= W; x += 20) {
        const h = 4 + Math.sin(x * 0.045) * 3.5 + Math.cos(x * 0.02) * 2;
        sCtx.lineTo(x, GROUND_Y - h);
      }
      sCtx.lineTo(W, GROUND_Y + 4);
      sCtx.closePath();
      sCtx.fill();

      // Draw detailed snowmen
      stageSnowmen.forEach((sm) => drawStageSnowman(sm, now));
    } else if (activeSeason === 'spring') {
      sCtx.fillStyle = 'rgba(255, 175, 208, 0.72)';
      sCtx.fillRect(0, GROUND_Y - 4, W, 8);
    } else if (activeSeason === 'summer') {
      sCtx.fillStyle = 'rgba(54, 148, 86, 0.85)';
      sCtx.fillRect(0, GROUND_Y - 5, W, 9);
    } else {
      sCtx.fillStyle = 'rgba(217, 108, 34, 0.78)';
      sCtx.fillRect(0, GROUND_Y - 4, W, 8);
    }

    // Flowers
    stageFlowers.forEach((fl) => {
      sCtx.strokeStyle = '#4caf50';
      sCtx.lineWidth = 2;
      sCtx.beginPath();
      sCtx.moveTo(fl.x, GROUND_Y - 2);
      sCtx.lineTo(fl.x, GROUND_Y - 15);
      sCtx.stroke();
      sCtx.fillStyle = fl.color;
      sCtx.beginPath();
      sCtx.arc(fl.x, GROUND_Y - 17, 5, 0, Math.PI * 2);
      sCtx.fill();
    });

    // Particles by season
    for (let i = 0; i < stageParticles.length; i++) {
      const p = stageParticles[i];
      p.phase += dt * 2.4;

      if (activeSeason === 'summer') {
        p.x += (Math.cos(p.phase) * 24 + p.vx * 0.4) * dt;
        p.y += (Math.sin(p.phase * 1.3) * 18) * dt;
        if (p.y < 14) p.y = GROUND_Y - 18;
        if (p.y > GROUND_Y - 10) p.y = 20;
      } else {
        p.vy += (stageWindBurst > 0 ? 110 : 0) * dt;
        if (p.vy > 36 && stageWindBurst <= 0) p.vy = 24 + p.hue * 22;
        p.x += (Math.sin(p.phase) * 18 + p.vx + stageWindBurst * 45) * dt;
        p.y += p.vy * dt;
        if (p.y > GROUND_Y - 2) {
          p.y = -6;
          p.x = Math.random() * W;
          p.vx = (Math.random() - 0.5) * 20;
          p.vy = 20 + Math.random() * 24;
        }
      }
      if (p.x < -8) p.x = W + 6;
      if (p.x > W + 8) p.x = -6;

      if (activeSeason === 'winter') {
        sCtx.fillStyle = 'rgba(255,255,255,0.9)';
        sCtx.beginPath();
        sCtx.arc(p.x, p.y, p.size * 0.72, 0, Math.PI * 2);
        sCtx.fill();
      } else if (activeSeason === 'spring') {
        sCtx.save();
        sCtx.translate(p.x, p.y);
        sCtx.rotate(p.phase);
        sCtx.fillStyle = p.hue > 0.4 ? '#ffb3d1' : '#ffe3ee';
        sCtx.beginPath();
        sCtx.ellipse(0, 0, p.size * 1.1, p.size * 0.55, 0, 0, Math.PI * 2);
        sCtx.fill();
        sCtx.restore();
      } else if (activeSeason === 'summer') {
        const pulse = 0.5 + 0.5 * Math.sin(p.phase * 2.5);
        sCtx.fillStyle = p.hue > 0.35
          ? `rgba(210, 255, 110, ${0.4 + pulse * 0.6})`
          : `rgba(255, 200, 90, ${0.4 + pulse * 0.6})`;
        sCtx.beginPath();
        sCtx.arc(p.x, p.y, p.size * (0.9 + pulse * 0.6), 0, Math.PI * 2);
        sCtx.fill();
      } else {
        sCtx.save();
        sCtx.translate(p.x, p.y);
        sCtx.rotate(p.phase);
        sCtx.fillStyle = ['#e87a24', '#ffd17d', '#d94826'][Math.floor(p.hue * 3) % 3];
        sCtx.beginPath();
        sCtx.ellipse(0, 0, p.size * 1.35, p.size * 0.75, 0, 0, Math.PI * 2);
        sCtx.fill();
        sCtx.restore();
      }
    }

    // Autumn rain streaks
    if (activeSeason === 'autumn' && stageRain) {
      sCtx.strokeStyle = 'rgba(130, 205, 255, 0.48)';
      sCtx.lineWidth = 1.3;
      const t = now * 0.015;
      for (let i = 0; i < 24; i++) {
        const rx = ((i * 37 + t * 14) % (W + 30)) - 15;
        const ry = ((i * 53 + t * 48) % GROUND_Y);
        sCtx.beginPath();
        sCtx.moveTo(rx, ry);
        sCtx.lineTo(rx - 4, ry + 14);
        sCtx.stroke();
      }
    }

    // Tractor animation + exhaust smoke (Winter)
    if (tractor.active && activeSeason === 'winter') {
      tractor.x += 86 * dt;
      tractor.wheelRot += 5.8 * dt;
      tractor.phase += dt;

      // Snow plume ahead of curved plow
      for (let i = 0; i < 3; i++) {
        stageSparks.push({
          x: tractor.x + 68,
          y: GROUND_Y - 5,
          vx: 38 + Math.random() * 68,
          vy: -48 - Math.random() * 70,
          life: 0.78,
          color: '#ffffff',
        });
      }
      // Diesel exhaust smoke puffs
      if (Math.random() < 0.45) {
        stageSmoke.push({
          x: tractor.x + 33,
          y: GROUND_Y - 31,
          vx: -14 - Math.random() * 14,
          vy: -18 - Math.random() * 16,
          r: 2.2 + Math.random() * 1.6,
          life: 1.0,
        });
      }

      drawStageTractor(now);
      if (tractor.x > W + 50) tractor.active = false;
    }

    // Exhaust smoke puffs
    for (let i = stageSmoke.length - 1; i >= 0; i--) {
      const smk = stageSmoke[i];
      smk.x += smk.vx * dt;
      smk.y += smk.vy * dt;
      smk.r += 4.5 * dt;
      smk.life -= dt * 0.9;
      if (smk.life <= 0) {
        stageSmoke.splice(i, 1);
        continue;
      }
      sCtx.fillStyle = `rgba(210, 218, 228, ${0.36 * smk.life})`;
      sCtx.beginPath();
      sCtx.arc(smk.x, smk.y, smk.r, 0, Math.PI * 2);
      sCtx.fill();
    }

    // Firework & plume sparks
    for (let i = stageSparks.length - 1; i >= 0; i--) {
      const sp = stageSparks[i];
      sp.vy += 120 * dt;
      sp.x += sp.vx * dt;
      sp.y += sp.vy * dt;
      sp.life -= dt * 1.15;
      if (sp.life <= 0) {
        stageSparks.splice(i, 1);
        continue;
      }
      sCtx.globalAlpha = Math.max(0, sp.life);
      sCtx.fillStyle = sp.color;
      sCtx.beginPath();
      sCtx.arc(sp.x, sp.y, 2.2, 0, Math.PI * 2);
      sCtx.fill();
    }
    sCtx.globalAlpha = 1;

    requestAnimationFrame(renderStage);
  }

  document.querySelectorAll('.season-pill').forEach((tab) => {
    tab.addEventListener('click', () => {
      activeSeason = tab.getAttribute('data-season') || 'winter';
      document.querySelectorAll('.season-pill').forEach((el) => {
        const selected = el === tab;
        el.classList.toggle('is-active', selected);
        el.setAttribute('aria-selected', String(selected));
      });
      demoCliCmd.textContent = `sswi --season ${activeSeason}`;
      updateSeasonControls();
      if (activeSeason === 'summer') stageFlowers = [{ x: 90, color: '#ffffff' }, { x: 240, color: '#ffd17d' }, { x: 350, color: '#67c7ff' }];
      else stageFlowers = [];
    });
  });

  demoActionButtons.forEach((btn) => {
    btn.addEventListener('click', () => {
      const action = btn.getAttribute('data-action');
      const cmd = btn.getAttribute('data-cmd');
      if (cmd) demoCliCmd.textContent = cmd;
      if (action) triggerStageAction(action);
    });
  });

  seedStageParticles();
  updateSeasonControls();
  requestAnimationFrame(renderStage);

  const demoClockTime = document.getElementById('demoClockTime');
  const demoClockDay = document.getElementById('demoClockDay');
  const demoClockMonth = document.getElementById('demoClockMonth');

  function updateDemoClock() {
    const now = new Date();
    if (demoClockTime) {
      const hh = String(now.getHours()).padStart(2, '0');
      const mm = String(now.getMinutes()).padStart(2, '0');
      demoClockTime.textContent = `${hh}:${mm}`;
    }
    if (demoClockDay) {
      demoClockDay.textContent = String(now.getDate());
    }
    if (demoClockMonth) {
      demoClockMonth.textContent = String(now.getMonth() + 1);
    }
  }

  updateDemoClock();
  window.setInterval(updateDemoClock, 5000);

  /* ========================================================================
     4. Material 3 Expressive Video Player & Chapter Seek Chips
     ======================================================================== */
  const videoFrame = document.getElementById('videoFrame');
  const videoCenterPlay = document.getElementById('videoCenterPlay');
  const videoPlayBtn = document.getElementById('videoPlayBtn');
  const videoTimeEl = document.getElementById('videoTime');
  const videoSeek = document.getElementById('videoSeek');
  const videoSeekFill = document.getElementById('videoSeekFill');
  const videoSeekMarkers = document.getElementById('videoSeekMarkers');
  const videoSpeedBtn = document.getElementById('videoSpeedBtn');
  const videoMuteBtn = document.getElementById('videoMuteBtn');
  const videoVolume = document.getElementById('videoVolume');
  const videoFullscreenBtn = document.getElementById('videoFullscreenBtn');
  const chapterChips = Array.from(document.querySelectorAll('.chapter-chip'));

  const PLAYBACK_RATES = [1, 1.25, 1.5, 0.5];
  let rateIndex = 0;
  let idleTimer = null;
  let isSeeking = false;

  function formatDuration(sec) {
    if (!Number.isFinite(sec) || sec < 0) return '00:00';
    const total = Math.floor(sec);
    const m = Math.floor(total / 60);
    const s = total % 60;
    return `${String(m).padStart(2, '0')}:${String(s).padStart(2, '0')}`;
  }

  function setActiveChapterChip(activeChip) {
    chapterChips.forEach((chip) => {
      chip.classList.toggle('is-active', chip === activeChip);
    });
  }

  function updateVideoProgressUI() {
    if (!sswiVideo) return;
    const dur = Number.isFinite(sswiVideo.duration) && sswiVideo.duration > 0 ? sswiVideo.duration : 46;
    const cur = sswiVideo.currentTime || 0;
    const pct = Math.min(100, Math.max(0, (cur / dur) * 100));
    if (!isSeeking && videoSeek) {
      videoSeek.value = String(Math.round(pct * 10));
    }
    if (videoSeekFill) {
      videoSeekFill.style.width = `${pct}%`;
    }
    if (videoTimeEl) {
      videoTimeEl.textContent = `${formatDuration(cur)} / ${formatDuration(dur)}`;
    }

    let currentChip = null;
    chapterChips.forEach((chip) => {
      const ct = Number(chip.getAttribute('data-time')) || 0;
      if (cur >= ct) currentChip = chip;
    });
    setActiveChapterChip(currentChip);
  }

  function renderSeekChapterMarkers() {
    if (!videoSeekMarkers || !sswiVideo) return;
    const dur = Number.isFinite(sswiVideo.duration) && sswiVideo.duration > 0 ? sswiVideo.duration : 46;
    videoSeekMarkers.innerHTML = '';
    chapterChips.forEach((chip) => {
      const t = Number(chip.getAttribute('data-time')) || 0;
      const pct = Math.min(99, Math.max(1, (t / dur) * 100));
      const dot = document.createElement('span');
      dot.className = 'md3-seek-dot';
      dot.style.left = `${pct}%`;
      videoSeekMarkers.appendChild(dot);
    });
  }

  function scheduleControlsHide() {
    if (!videoFrame || !sswiVideo) return;
    videoFrame.classList.remove('is-idle');
    window.clearTimeout(idleTimer);
    if (!sswiVideo.paused) {
      idleTimer = window.setTimeout(() => {
        videoFrame.classList.add('is-idle');
      }, 2400);
    }
  }

  function togglePlayPause() {
    if (!sswiVideo) return;
    if (sswiVideo.paused) {
      sswiVideo.play().catch(() => {});
    } else {
      sswiVideo.pause();
    }
  }

  function syncPlayState() {
    if (!videoFrame || !sswiVideo) return;
    const playing = !sswiVideo.paused && !sswiVideo.ended;
    videoFrame.classList.toggle('is-playing', playing);
    if (playing) {
      scheduleControlsHide();
    } else {
      window.clearTimeout(idleTimer);
      videoFrame.classList.remove('is-idle');
    }
  }

  function syncMuteState() {
    if (!videoFrame || !sswiVideo) return;
    const muted = sswiVideo.muted || sswiVideo.volume === 0;
    videoFrame.classList.toggle('is-muted', muted);
    if (videoVolume && !muted) {
      videoVolume.value = String(sswiVideo.volume);
    } else if (videoVolume && muted) {
      videoVolume.value = '0';
    }
  }

  function seekVideoTo(time, chip) {
    if (!sswiVideo) return;
    setActiveChapterChip(chip);
    scheduleControlsHide();

    const applySeek = () => {
      sswiVideo.currentTime = time;
      updateVideoProgressUI();
      sswiVideo.play().catch(() => {});
    };

    if (sswiVideo.readyState >= 1) {
      applySeek();
    } else {
      sswiVideo.addEventListener('loadedmetadata', applySeek, { once: true });
      sswiVideo.load();
    }
  }

  if (sswiVideo) {
    sswiVideo.addEventListener('click', togglePlayPause);
    sswiVideo.addEventListener('play', syncPlayState);
    sswiVideo.addEventListener('pause', syncPlayState);
    sswiVideo.addEventListener('ended', syncPlayState);
    sswiVideo.addEventListener('volumechange', syncMuteState);
    sswiVideo.addEventListener('timeupdate', updateVideoProgressUI);
    sswiVideo.addEventListener('loadedmetadata', () => {
      renderSeekChapterMarkers();
      updateVideoProgressUI();
    });
  }

  if (videoCenterPlay) videoCenterPlay.addEventListener('click', togglePlayPause);
  if (videoPlayBtn) videoPlayBtn.addEventListener('click', togglePlayPause);

  if (videoSeek) {
    videoSeek.addEventListener('input', () => {
      isSeeking = true;
      const pct = Number(videoSeek.value) / 10;
      if (videoSeekFill) videoSeekFill.style.width = `${pct}%`;
      if (sswiVideo) {
        const dur = Number.isFinite(sswiVideo.duration) && sswiVideo.duration > 0 ? sswiVideo.duration : 46;
        const target = (pct / 100) * dur;
        if (videoTimeEl) {
          videoTimeEl.textContent = `${formatDuration(target)} / ${formatDuration(dur)}`;
        }
      }
    });

    videoSeek.addEventListener('change', () => {
      const pct = Number(videoSeek.value) / 1000;
      const commitSeek = () => {
        const dur = Number.isFinite(sswiVideo.duration) && sswiVideo.duration > 0 ? sswiVideo.duration : 46;
        sswiVideo.currentTime = pct * dur;
        isSeeking = false;
        updateVideoProgressUI();
      };
      if (sswiVideo) {
        if (sswiVideo.readyState >= 1) commitSeek();
        else {
          sswiVideo.addEventListener('loadedmetadata', commitSeek, { once: true });
          sswiVideo.load();
        }
      } else {
        isSeeking = false;
      }
    });
  }

  if (videoSpeedBtn && sswiVideo) {
    videoSpeedBtn.addEventListener('click', () => {
      rateIndex = (rateIndex + 1) % PLAYBACK_RATES.length;
      const rate = PLAYBACK_RATES[rateIndex];
      sswiVideo.playbackRate = rate;
      videoSpeedBtn.textContent = `${rate}×`;
    });
  }

  if (videoMuteBtn && sswiVideo) {
    videoMuteBtn.addEventListener('click', () => {
      sswiVideo.muted = !sswiVideo.muted;
      if (!sswiVideo.muted && sswiVideo.volume === 0) {
        sswiVideo.volume = 0.8;
      }
      syncMuteState();
    });
  }

  if (videoVolume && sswiVideo) {
    videoVolume.addEventListener('input', () => {
      const vol = Number(videoVolume.value);
      sswiVideo.volume = vol;
      sswiVideo.muted = vol === 0;
      syncMuteState();
    });
  }

  if (videoFullscreenBtn && videoFrame) {
    videoFullscreenBtn.addEventListener('click', () => {
      if (document.fullscreenElement === videoFrame) {
        document.exitFullscreen().catch(() => {});
      } else if (videoFrame.requestFullscreen) {
        videoFrame.requestFullscreen().catch(() => {});
      }
    });
  }

  if (videoFrame) {
    videoFrame.addEventListener('mousemove', scheduleControlsHide, { passive: true });
    videoFrame.addEventListener('focusin', scheduleControlsHide);
    videoFrame.addEventListener('keydown', (e) => {
      if (e.target === videoSeek || e.target === videoVolume) return;
      if (e.key === ' ' || e.key.toLowerCase() === 'k') {
        e.preventDefault();
        togglePlayPause();
      } else if (e.key.toLowerCase() === 'm' && videoMuteBtn) {
        videoMuteBtn.click();
      } else if (e.key.toLowerCase() === 'f' && videoFullscreenBtn) {
        videoFullscreenBtn.click();
      } else if (e.key === 'ArrowLeft' && sswiVideo) {
        e.preventDefault();
        sswiVideo.currentTime = Math.max(0, sswiVideo.currentTime - 5);
      } else if (e.key === 'ArrowRight' && sswiVideo) {
        e.preventDefault();
        sswiVideo.currentTime = Math.min(sswiVideo.duration || 46, sswiVideo.currentTime + 5);
      }
    });
  }

  chapterChips.forEach((chip) => {
    chip.addEventListener('click', () => {
      const time = Number(chip.getAttribute('data-time')) || 0;
      seekVideoTo(time, chip);
    });
  });

  renderSeekChapterMarkers();
  updateVideoProgressUI();
  syncMuteState();

  /* ========================================================================
     5. Distro Tabs & Copy to Clipboard
     ======================================================================== */
  document.querySelectorAll('.distro-tab').forEach((tab) => {
    tab.addEventListener('click', () => {
      const distro = tab.getAttribute('data-distro');
      document.querySelectorAll('.distro-tab').forEach((el) => {
        const selected = el === tab;
        el.classList.toggle('is-active', selected);
        el.setAttribute('aria-selected', String(selected));
      });
      if (distro && DISTRO_COMMANDS[distro]) {
        distroCmdEl.textContent = DISTRO_COMMANDS[distro];
      }
    });
  });

  async function copyTextWithFeedback(text, labelEl, origText) {
    try {
      await navigator.clipboard.writeText(text);
      if (labelEl) {
        labelEl.textContent = I18N[currentLang]['dl.copied'];
        window.setTimeout(() => {
          labelEl.textContent = origText;
        }, 1800);
      }
    } catch (_) {
      // ignore clipboard errors in restricted contexts
    }
  }

  copyDistroBtn.addEventListener('click', () => {
    copyTextWithFeedback(distroCmdEl.textContent || '', null, '');
    copyDistroBtn.classList.add('is-active');
    window.setTimeout(() => copyDistroBtn.classList.remove('is-active'), 1200);
  });

  copyInstallBtn.addEventListener('click', () => {
    const cmd = 'git clone https://github.com/semyqofu/sswi.git && cd sswi && ./install.sh --enable-service';
    copyTextWithFeedback(cmd, copyInstallLabel, I18N[currentLang]['dl.copyCta']);
  });

  /* ========================================================================
     6. Native Dialog Lightbox for Screenshots
     ======================================================================== */
  function renderLightbox(index) {
    activeShotIndex = (index + SHOTS.length) % SHOTS.length;
    const shot = SHOTS[activeShotIndex];
    const dict = I18N[currentLang];
    lightboxImg.src = shot.src;
    lightboxImg.alt = dict[shot.titleKey];
    lightboxTitle.textContent = dict[shot.titleKey];
    lightboxDesc.textContent = dict[shot.descKey];
  }

  document.querySelectorAll('.shot-card__trigger').forEach((btn) => {
    btn.addEventListener('click', () => {
      const idx = Number(btn.getAttribute('data-shot-index')) || 0;
      renderLightbox(idx);
      lightbox.showModal();
    });
  });

  lightboxClose.addEventListener('click', () => lightbox.close());
  lightboxPrev.addEventListener('click', () => renderLightbox(activeShotIndex - 1));
  lightboxNext.addEventListener('click', () => renderLightbox(activeShotIndex + 1));

  lightbox.addEventListener('click', (event) => {
    if (event.target === lightbox) {
      lightbox.close();
    }
  });

  lightbox.addEventListener('keydown', (event) => {
    if (event.key === 'ArrowLeft') renderLightbox(activeShotIndex - 1);
    if (event.key === 'ArrowRight') renderLightbox(activeShotIndex + 1);
  });
})();
