// Paradox Workshop: right-click rotates or removes parts, so the browser's context menu must not open over the game.
// Staged through Build/Wasm/Template and loaded by the page's intro-shell slot (IntroShellScript). It does not register a
// shell, so the default loading cover stays as it is.
(function () {
  function block(e) { e.preventDefault(); }
  document.addEventListener('contextmenu', block, { capture: true });
  // Some browsers also open the menu on a long right-press of the canvas; stop the auxiliary-click default too.
  document.addEventListener('auxclick', function (e) { if (e.button === 2) e.preventDefault(); }, { capture: true });
})();
