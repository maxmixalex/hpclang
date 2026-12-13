// Keep links to the former single-page SDK guide working after the split.
if (/\/sdk\/getting-started\/(?:index\.html)?$/.test(location.pathname)) {
  const sections = new Map([
    ["build-an-application-with-the-installed-sdk", "./"],
    ["requirements", "#get-the-tools"],
    ["install", "../installation/#install-from-source"],
    ["distribute-or-unpack-the-sdk", "../installation/"],
    ["build-the-c-and-c-examples", "#build-hello"],
    ["own-calculator-objects-in-c", "../cpp/#own-calculator-objects-in-c"],
    ["own-directory-handles-and-iterators", "../cpp/#own-directory-handles-and-iterators"],
    ["public-api-conventions", "../api-conventions/"],
    ["recover-port-2-writes", "../ports/#recover-port-2-writes"],
    ["experimental-automatic-space-recovery", "../ports/#experimental-automatic-space-recovery"],
    ["find-a-classic-stock-library", "../ports/#find-a-classic-stock-library"],
    ["migrate-hpgcc-source", "../migration/"],
    ["package-an-hp39-aplet", "../aplet/"],
    ["transfer-and-start-the-hp39-aplet", "../aplet/#transfer-and-start-the-hp39-aplet"],
    ["transfer-and-launch-on-hp48gii-hp49g-or-hp50g", "../armtoolbox/"],
    ["run-notebook-without-library-275", "../notebook/"],
    ["choose-services-at-runtime", "../services/"],
    ["play-a-calculator-tone", "../tone/"],
    ["sdk-validation", "../installation/#sdk-validation"],
  ]);

  function followBookmark() {
    const target = sections.get(location.hash.slice(1));
    if (target) location.replace(target);
  }

  followBookmark();
  window.addEventListener("hashchange", followBookmark);
}
