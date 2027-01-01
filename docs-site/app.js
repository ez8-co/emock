// EMOCK Documentation Site interactivity: 7-language i18n (EN default, ZH/JA/KO/DE/FR/ES), theme toggle, sidebar search, copy buttons, tabs, 3-column scroll-spy
(function () {
  const root = document.documentElement;
  const SUPPORTED_LANGS = ["en", "zh", "ja", "ko", "de", "fr", "es"];
  const HTML_LANG_MAP = {
    en: "en",
    zh: "zh-CN",
    ja: "ja",
    ko: "ko",
    de: "de",
    fr: "fr",
    es: "es",
  };
  const UI_STRINGS = {
    en: { title: "EMOCK Docs — Non-Intrusive C/C++ Mocking", search: "Filter docs...", dark: "Dark", light: "Light", copy: "Copy", copied: "Copied!", failed: "Failed" },
    zh: { title: "EMOCK 文档 — 非侵入式 C/C++ Mock 框架", search: "筛选文档目录...", dark: "深色", light: "浅色", copy: "复制", copied: "已复制!", failed: "失败" },
    ja: { title: "EMOCK ドキュメント — 非侵襲型 C/C++ モック", search: "ドキュメントを検索...", dark: "ダーク", light: "ライト", copy: "コピー", copied: "コピー済!", failed: "失敗" },
    ko: { title: "EMOCK 문서 — 비침투적 C/C++ 모킹", search: "문서 필터...", dark: "다크", light: "라이트", copy: "복사", copied: "복사됨!", failed: "실패" },
    de: { title: "EMOCK Docs — Nicht-invasives C/C++-Mocking", search: "Dokumentation filtern...", dark: "Dunkel", light: "Hell", copy: "Kopieren", copied: "Kopiert!", failed: "Fehler" },
    fr: { title: "EMOCK Docs — Mocking C/C++ non intrusif", search: "Filtrer la doc...", dark: "Sombre", light: "Clair", copy: "Copier", copied: "Copié !", failed: "Échec" },
    es: { title: "EMOCK Docs — Mocking C/C++ no intrusivo", search: "Filtrar docs...", dark: "Oscuro", light: "Claro", copy: "Copiar", copied: "¡Copiado!", failed: "Error" },
  };

  // Cache original English HTML and normalized lookup key for every [data-lang="en"] node
  const enNodes = Array.from(document.querySelectorAll('span[data-lang="en"]')).map((el) => {
    const orig = el.innerHTML;
    const key = orig.trim().replace(/\s+/g, " ");
    return { el, orig, key };
  });

  let currentLang = "en";

  const syncThemeLabel = () => {
    const toggle = document.getElementById("theme-toggle");
    if (!toggle) return;
    const dark = root.getAttribute("data-theme") === "dark";
    const ui = UI_STRINGS[currentLang] || UI_STRINGS.en;
    toggle.textContent = dark ? ui.light : ui.dark;
  };

  const syncCopyLabels = () => {
    const ui = UI_STRINGS[currentLang] || UI_STRINGS.en;
    document.querySelectorAll(".copy-btn").forEach((btn) => {
      btn.textContent = ui.copy;
    });
  };

  const setLang = (lang) => {
    if (!SUPPORTED_LANGS.includes(lang)) lang = "en";
    currentLang = lang;
    localStorage.setItem("emock-lang", lang);

    // Native CSS toggle handles "zh" vs "en"; JA/KO/DE/FR/ES reuse the visible "en" slots with dictionary substitution
    root.setAttribute("data-lang", lang === "zh" ? "zh" : "en");
    root.setAttribute("lang", HTML_LANG_MAP[lang] || "en");

    if (lang === "en") {
      enNodes.forEach(({ el, orig }) => {
        if (el.innerHTML !== orig) el.innerHTML = orig;
      });
    } else if (lang !== "zh") {
      const dict = (window.EMOCK_I18N && window.EMOCK_I18N[lang]) || {};
      enNodes.forEach(({ el, orig, key }) => {
        el.innerHTML = Object.prototype.hasOwnProperty.call(dict, key) ? dict[key] : orig;
      });
    }

    const select = document.getElementById("lang-select");
    if (select && select.value !== lang) select.value = lang;

    const ui = UI_STRINGS[lang] || UI_STRINGS.en;
    document.title = ui.title;
    const search = document.getElementById("nav-search");
    if (search) search.placeholder = ui.search;

    syncThemeLabel();
    syncCopyLabels();
  };

  // 1. Theme state (Light / Dark)
  const savedTheme = localStorage.getItem("emock-theme");
  if (savedTheme) root.setAttribute("data-theme", savedTheme);

  const toggle = document.getElementById("theme-toggle");
  if (toggle) {
    toggle.addEventListener("click", () => {
      const next = root.getAttribute("data-theme") === "dark" ? "light" : "dark";
      root.setAttribute("data-theme", next);
      localStorage.setItem("emock-theme", next);
      syncThemeLabel();
    });
  }

  // 2. Language state (EN default; supports ?lang=... and localStorage)
  const urlLang = new URLSearchParams(window.location.search).get("lang");
  const savedLang = localStorage.getItem("emock-lang");
  const initialLang = SUPPORTED_LANGS.includes(urlLang)
    ? urlLang
    : (SUPPORTED_LANGS.includes(savedLang) ? savedLang : "en");

  const langSelect = document.getElementById("lang-select");
  if (langSelect) {
    langSelect.addEventListener("change", (e) => setLang(e.target.value));
  }
  setLang(initialLang);

  // 3. Copy buttons
  document.querySelectorAll(".copy-btn").forEach((btn) => {
    btn.addEventListener("click", async () => {
      const code = btn.closest(".code-wrap").querySelector("pre code").textContent;
      const ui = UI_STRINGS[currentLang] || UI_STRINGS.en;
      try {
        await navigator.clipboard.writeText(code);
        btn.textContent = ui.copied;
        setTimeout(() => {
          const curUi = UI_STRINGS[currentLang] || UI_STRINGS.en;
          btn.textContent = curUi.copy;
        }, 1400);
      } catch {
        btn.textContent = ui.failed;
      }
    });
  });

  // 4. Recipe tabs (scoped per tab container)
  document.querySelectorAll(".tab-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
      const target = btn.dataset.tab;
      const scope = btn.closest(".tab-group") || btn.closest("section");
      scope.querySelectorAll(".tab-btn").forEach((b) => b.classList.toggle("active", b === btn));
      scope.querySelectorAll(".tab-panel").forEach((p) => p.classList.toggle("active", p.id === target));
    });
  });

  // 5. Left sidebar quick filter
  const searchInput = document.getElementById("nav-search");
  if (searchInput) {
    searchInput.addEventListener("input", () => {
      const q = searchInput.value.trim().toLowerCase();
      document.querySelectorAll(".sidebar .nav-item").forEach((item) => {
        const match = !q || item.textContent.toLowerCase().includes(q);
        item.classList.toggle("hidden", !match);
      });
    });
  }

  // 6. Scroll-spy for left sidebar & right TOC
  const sideLinks = Array.from(document.querySelectorAll(".sidebar .nav-item"));
  const sideTargets = sideLinks.map((a) => document.querySelector(a.getAttribute("href"))).filter(Boolean);
  const tocLinks = Array.from(document.querySelectorAll(".toc .toc-link"));
  const tocTargets = tocLinks.map((a) => document.querySelector(a.getAttribute("href"))).filter(Boolean);

  const onScroll = () => {
    const y = window.scrollY + 100;
    let sIdx = 0;
    sideTargets.forEach((sec, idx) => {
      if (sec.offsetTop <= y) sIdx = idx;
    });
    sideLinks.forEach((a, idx) => a.classList.toggle("active", idx === sIdx));

    let tIdx = 0;
    tocTargets.forEach((el, idx) => {
      if (el.offsetTop <= y) tIdx = idx;
    });
    tocLinks.forEach((a, idx) => a.classList.toggle("active", idx === tIdx));
  };
  window.addEventListener("scroll", onScroll, { passive: true });
  onScroll();
})();
