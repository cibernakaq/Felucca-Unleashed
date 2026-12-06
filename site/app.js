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

  const docsFilterBtns = document.querySelectorAll(".docs-filter-btn");
  const docCards = document.querySelectorAll(".doc-card");
  docsFilterBtns.forEach((btn) => {
    btn.addEventListener("click", () => {
      const cat = btn.dataset.docsFilter || "all";
      docsFilterBtns.forEach((b) => {
        const active = b === btn;
        b.classList.toggle("is-active", active);
        b.setAttribute("aria-pressed", active ? "true" : "false");
      });
      docCards.forEach((card) => {
        const cats = (card.dataset.docsCat || "").split(/\s+/).filter(Boolean);
        const show = cat === "all" || cats.includes(cat);
        card.classList.toggle("is-hidden", !show);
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

  const tierTabs = document.querySelectorAll(".tier-tab");
  const tierDetail = document.getElementById("tier-detail");
  const tierCopy = {
    bronze: {
      label: "Bronze Tier:",
      text: "Recognition in project CREDITS.md, release notes, and the showcase sponsor roster.",
    },
    silver: {
      label: "Silver Tier:",
      text: "Dedicated hardware/MIDI controller QA testing, showcase badge, and compatibility listing.",
    },
    gold: {
      label: "Gold Tier:",
      text: "Featured plug-and-play controller profile in FrankenLucca Studio plus prominent release-note partnership.",
    },
  };
  tierTabs.forEach((tab) => {
    tab.addEventListener("click", () => {
      const key = tab.dataset.tier || "bronze";
      tierTabs.forEach((t) => {
        const active = t === tab;
        t.classList.toggle("is-active", active);
        t.setAttribute("aria-selected", active ? "true" : "false");
      });
      const info = tierCopy[key];
      if (tierDetail && info) {
        tierDetail.textContent = "";
        const strong = document.createElement("strong");
        strong.textContent = info.label + " ";
        tierDetail.appendChild(strong);
        tierDetail.appendChild(document.createTextNode(info.text));
      }
    });
  });
})();
