// EMOCK Documentation Site interactivity: EN/ZH i18n, theme toggle, sidebar search, copy buttons, tabs, 3-column scroll-spy
(function () {
  const root = document.documentElement;

  // 1. Language state (EN default, ZH optional) with URL query & localStorage persistence
  const urlLang = new URLSearchParams(window.location.search).get("lang");
  const savedLang = localStorage.getItem("emock-lang");
  const defaultLang = (urlLang === "zh" || urlLang === "en") ? urlLang : (savedLang === "zh" ? "zh" : "en");
  const setLang = (lang) => {
    root.setAttribute("data-lang", lang);
    root.setAttribute("lang", lang === "zh" ? "zh-CN" : "en");
    localStorage.setItem("emock-lang", lang);
    document.querySelectorAll(".lang-btn").forEach((b) => {
      b.classList.toggle("active", b.dataset.setLang === lang);
    });
    const search = document.getElementById("nav-search");
    if (search) {
      search.placeholder = lang === "zh" ? "筛选文档目录..." : "Filter docs...";
    }
    syncThemeLabel();
  };

  // 2. Theme state (Light / Dark)
  const savedTheme = localStorage.getItem("emock-theme");
  if (savedTheme) root.setAttribute("data-theme", savedTheme);

  const toggle = document.getElementById("theme-toggle");
  const syncThemeLabel = () => {
    if (!toggle) return;
    const dark = root.getAttribute("data-theme") === "dark";
    const zh = root.getAttribute("data-lang") === "zh";
    toggle.textContent = zh ? (dark ? "浅色" : "深色") : (dark ? "Light" : "Dark");
  };

  if (toggle) {
    toggle.addEventListener("click", () => {
      const next = root.getAttribute("data-theme") === "dark" ? "light" : "dark";
      root.setAttribute("data-theme", next);
      localStorage.setItem("emock-theme", next);
      syncThemeLabel();
    });
  }

  document.querySelectorAll(".lang-btn").forEach((btn) => {
    btn.addEventListener("click", () => setLang(btn.dataset.setLang));
  });
  setLang(defaultLang);

  // 3. Copy buttons
  document.querySelectorAll(".copy-btn").forEach((btn) => {
    btn.addEventListener("click", async () => {
      const code = btn.closest(".code-wrap").querySelector("pre code").textContent;
      const zh = root.getAttribute("data-lang") === "zh";
      try {
        await navigator.clipboard.writeText(code);
        btn.textContent = zh ? "已复制!" : "Copied!";
        setTimeout(() => (btn.textContent = zh ? "复制" : "Copy"), 1400);
      } catch {
        btn.textContent = zh ? "失败" : "Failed";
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
