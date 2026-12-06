// SPDX-License-Identifier: GPL-3.0-only
(() => {
  const heroImg = document.getElementById("hero-img");
  const heroCap = document.getElementById("hero-caption");
  const stageTabs = document.querySelectorAll(".stage-tab");

  stageTabs.forEach((tab) => {
    tab.addEventListener("click", () => {
      stageTabs.forEach((t) => {
        t.classList.remove("is-active");
        t.setAttribute("aria-selected", "false");
      });
      tab.classList.add("is-active");
      tab.setAttribute("aria-selected", "true");
      if (heroImg && tab.dataset.img) {
        heroImg.src = tab.dataset.img;
        heroImg.alt = tab.dataset.title || "FrankenLucca preview";
      }
      if (heroCap) {
        const spans = heroCap.querySelectorAll("span");
        if (spans[0]) spans[0].textContent = tab.dataset.title || "";
        if (spans[1]) spans[1].textContent = tab.dataset.sub || "";
      }
    });
  });

  const filterBtns = document.querySelectorAll(".filter-btn");
  const shots = document.querySelectorAll(".shot");
  filterBtns.forEach((btn) => {
    btn.addEventListener("click", () => {
      const cat = btn.dataset.filter || "all";
      filterBtns.forEach((b) => b.classList.toggle("is-active", b === btn));
      shots.forEach((shot) => {
        const show = cat === "all" || shot.dataset.cat === cat;
        shot.classList.toggle("is-hidden", !show);
      });
    });
  });

  const dlg = document.getElementById("lightbox");
  const dlgImg = document.getElementById("lightbox-img");
  const dlgCap = document.getElementById("lightbox-cap");
  const dlgClose = document.getElementById("lightbox-close");

  if (dlg && dlgImg && dlgCap) {
    shots.forEach((shot) => {
      shot.addEventListener("click", () => {
        const img = shot.querySelector("img");
        const title = shot.querySelector("figcaption strong")?.textContent || "";
        const sub = shot.querySelector("figcaption span")?.textContent || "";
        if (!img) return;
        dlgImg.src = img.src;
        dlgImg.alt = img.alt;
        dlgCap.textContent = sub ? `${title} — ${sub}` : title;
        dlg.showModal();
      });
    });

    dlgClose?.addEventListener("click", () => dlg.close());
    dlg.addEventListener("click", (e) => {
      const r = dlg.getBoundingClientRect();
      if (e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom) {
        dlg.close();
      }
    });
  }
})();
