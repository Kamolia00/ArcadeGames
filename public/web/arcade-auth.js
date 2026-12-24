// Firebase username/password login + global leaderboard for the web build.
//
// Firebase Auth requires an email-shaped login, so each username is mapped to
// a hidden internal address: <lowercase_username>@users.arcadegames.app
// No email field is shown, no verification email is ever sent, and usernames
// are unique because Firebase Auth enforces unique internal addresses.
//
// If firebase-config.js still has placeholders, a local test backend backed by
// localStorage is used instead so the UI flow can be tested offline.

const FIREBASE_VERSION = "11.0.0";
const FIREBASE_CDN = `https://www.gstatic.com/firebasejs/${FIREBASE_VERSION}`;
const USER_ALIAS_DOMAIN = "users.arcadegames.app";
const ADMIN_USERNAME = "kamolia";
const ADMIN_PASSWORD = "676769";

const TEST_USERS_KEY = "arcadeTestUsersV1";
const TEST_SESSION_KEY = "arcadeTestSessionV1";
const TEST_BOARDS_KEY = "arcadeTestLeaderboardsV1";

const overlay = document.getElementById("authOverlay");
const form = document.getElementById("authForm");
const subtitle = document.getElementById("authSub");
const loginTab = document.getElementById("authLoginTab");
const usernameInput = document.getElementById("authUsername");
const passwordInput = document.getElementById("authPassword");
const submitBtn = document.getElementById("authSubmit");
const switchBtn = document.getElementById("authSwitch");
const hintMode = document.getElementById("authHintMode");
const messageEl = document.getElementById("authMessage");
const backendBadge = document.getElementById("authBackendBadge");
const logoutBtn = document.getElementById("logoutBtn");
const canvas = document.getElementById("canvas");

const firebaseConfig = window.ARCADE_FIREBASE_CONFIG || {};
const REQUIRED_CONFIG_KEYS = ["apiKey", "authDomain", "projectId", "appId"];

function configIsComplete(cfg) {
  return REQUIRED_CONFIG_KEYS.every((key) => {
    const value = cfg && cfg[key];
    return typeof value === "string" && value.length > 0 && !value.includes("REPLACE_WITH");
  });
}

function normalizeUsername(raw) {
  return String(raw || "").trim().toLowerCase();
}

function validUsername(username) {
  return /^[a-z0-9_]{3,20}$/.test(username);
}

function toAlias(username) {
  return `${username}@${USER_ALIAS_DOMAIN}`;
}

function makeError(code, message) {
  const error = new Error(message || code);
  error.code = code;
  return error;
}

function readJsonStorage(key, fallback) {
  try {
    const raw = localStorage.getItem(key);
    return raw ? JSON.parse(raw) : fallback;
  } catch (_) {
    return fallback;
  }
}

// Local test-mode login sessions are kept in sessionStorage so every browser
// tab stays logged in as its own account (and reloads restore that account),
// while accounts and leaderboards in localStorage are shared by all tabs.
function readTestSession() {
  try {
    let session = sessionStorage.getItem(TEST_SESSION_KEY);
    if (!session) {
      const legacy = localStorage.getItem(TEST_SESSION_KEY);
      if (legacy) {
        sessionStorage.setItem(TEST_SESSION_KEY, legacy);
        localStorage.removeItem(TEST_SESSION_KEY);
        session = legacy;
      }
    }
    return session;
  } catch (_) {
    return null;
  }
}

function writeTestSession(username) {
  try {
    sessionStorage.setItem(TEST_SESSION_KEY, username);
    localStorage.removeItem(TEST_SESSION_KEY);
  } catch (_) {}
}

function clearTestSession() {
  try {
    sessionStorage.removeItem(TEST_SESSION_KEY);
    localStorage.removeItem(TEST_SESSION_KEY);
  } catch (_) {}
}

// ---------------------------------------------------------------------------
// Local test backend (used only while firebase-config.js has placeholders)
// ---------------------------------------------------------------------------
function createLocalTestBackend() {
  function loadUsers() {
    const users = readJsonStorage(TEST_USERS_KEY, {});
    if (!users[ADMIN_USERNAME]) {
      users[ADMIN_USERNAME] = { username: ADMIN_USERNAME, password: ADMIN_PASSWORD };
      saveUsers(users);
    }
    return users;
  }

  function saveUsers(users) {
    localStorage.setItem(TEST_USERS_KEY, JSON.stringify(users));
  }

  function loadBoards() {
    return readJsonStorage(TEST_BOARDS_KEY, {});
  }

  function saveBoards(boards) {
    localStorage.setItem(TEST_BOARDS_KEY, JSON.stringify(boards));
  }

  return {
    kind: "local-test",
    label: "LOCAL TEST MODE - no Firebase connected yet",

    async restore() {
      const session = readTestSession();
      const users = loadUsers();
      if (session && users[session]) {
        return { username: users[session].username };
      }
      return null;
    },

    async login(username, password) {
      const users = loadUsers();
      const account = users[username];
      if (!account || account.password !== password) {
        throw makeError("auth/invalid-credential", "No matching account");
      }
      writeTestSession(username);
      return { username: account.username };
    },

    async register(username, password) {
      const users = loadUsers();
      if (users[username]) {
        throw makeError("auth/email-already-in-use", "Username already exists");
      }
      // Test mode only: localStorage is not secure storage.
      users[username] = { username, password };
      saveUsers(users);
      writeTestSession(username);
      return { username };
    },

    async logout() {
      clearTestSession();
    },

    async submitScore(gameKey, score, level = 0, displayName = null) {
      const session = readTestSession();
      if (!session) return false;

      const boards = loadBoards();
      const board = boards[gameKey] || {};
      const cleanScore = Math.max(0, Math.floor(Number(score) || 0));
      const existing = board[session];

      if (!existing || cleanScore > existing.score) {
        board[session] = {
          username: displayName || session,
          score: cleanScore,
          level: Math.max(0, Math.floor(Number(level) || 0)),
          updatedAt: Date.now()
        };
        boards[gameKey] = board;
        saveBoards(boards);
      }
      return true;
    },

    async getTop(gameKey, max = 50) {
      const board = loadBoards()[gameKey] || {};
      return Object.entries(board)
        .map(([owner, entry]) => ({ uid: owner, ...entry }))
        .sort((a, b) => b.score - a.score)
        .slice(0, max);
    }
  };
}

// ---------------------------------------------------------------------------
// Firebase backend (Auth + Firestore)
// ---------------------------------------------------------------------------
async function createFirebaseBackend(cfg) {
  const [appSdk, authSdk, dbSdk] = await Promise.all([
    import(`${FIREBASE_CDN}/firebase-app.js`),
    import(`${FIREBASE_CDN}/firebase-auth.js`),
    import(`${FIREBASE_CDN}/firebase-firestore.js`)
  ]);

  const app = appSdk.initializeApp(cfg);
  const auth = authSdk.getAuth(app);
  const db = dbSdk.getFirestore(app);

  try {
    // Session persistence keeps each browser tab signed in as its own account
    // (it survives reloads) so two tabs can test two different players.
    const persistence = authSdk.browserSessionPersistence || authSdk.browserLocalPersistence;
    await authSdk.setPersistence(auth, persistence);
  } catch (err) {
    console.warn("[Arcade auth] Session persistence unavailable, using default.", err);
  }

  let currentUser = null;

  async function profileFromAuthUser(user) {
    if (!user) return null;

    let username = user.email ? user.email.split("@")[0] : "player";
    let best = {};
    try {
      const snap = await dbSdk.getDoc(dbSdk.doc(db, "users", user.uid));
      if (snap.exists()) {
        const data = snap.data();
        if (typeof data.username === "string" && data.username) username = data.username;
        if (data.best && typeof data.best === "object") best = data.best;
      }
    } catch (err) {
      // Login still works from Auth even if the profile document is not readable.
      console.warn("[Arcade auth] Could not load user profile.", err);
    }

    return { uid: user.uid, username, best };
  }

  return {
    kind: "firebase",
    label: "FIREBASE CONNECTED",

    async restore() {
      const user = await new Promise((resolve, reject) => {
        let settled = false;
        const unsubscribe = authSdk.onAuthStateChanged(
          auth,
          (u) => {
            if (settled) return;
            settled = true;
            unsubscribe();
            resolve(u);
          },
          (err) => {
            if (settled) return;
            settled = true;
            reject(err);
          }
        );
      });
      currentUser = await profileFromAuthUser(user);
      return currentUser;
    },

    async login(username, password) {
      const cred = await authSdk.signInWithEmailAndPassword(auth, toAlias(username), password);
      currentUser = await profileFromAuthUser(cred.user);
      return currentUser;
    },

    async register(username, password) {
      const cred = await authSdk.createUserWithEmailAndPassword(auth, toAlias(username), password);

      try {
        await dbSdk.setDoc(dbSdk.doc(db, "users", cred.user.uid), {
          username,
          usernameLower: username,
          createdAt: dbSdk.serverTimestamp()
        });
      } catch (err) {
        // Auth account exists now; keep the player logged in even if the
        // optional Firestore profile write failed (for example, rules not
        // published yet). Leaderboard writes will still require Firestore.
        console.warn("[Arcade auth] Could not create Firestore profile.", err);
      }

      currentUser = { uid: cred.user.uid, username, best: {} };
      return currentUser;
    },

    async logout() {
      await authSdk.signOut(auth);
      currentUser = null;
    },

    // Makes sure the hidden built-in admin account exists on first load.
    // Signs out again afterwards so the login screen is still shown.
    async ensureAdminAccount() {
      const alias = toAlias(ADMIN_USERNAME);
      try {
        await authSdk.signInWithEmailAndPassword(auth, alias, ADMIN_PASSWORD);
        await authSdk.signOut(auth);
        return;
      } catch (err) {
        const code = err && err.code;
        const canCreate = [
          "auth/invalid-credential",
          "auth/invalid-login-credentials",
          "auth/user-not-found",
          "auth/wrong-password"
        ].includes(code);
        if (!canCreate) {
          console.warn("[Arcade auth] Admin account check failed.", err);
          return;
        }
      }

      try {
        const cred = await authSdk.createUserWithEmailAndPassword(auth, alias, ADMIN_PASSWORD);
        try {
          await dbSdk.setDoc(dbSdk.doc(db, "users", cred.user.uid), {
            username: ADMIN_USERNAME,
            usernameLower: ADMIN_USERNAME,
            createdAt: dbSdk.serverTimestamp()
          });
        } catch (err) {
          console.warn("[Arcade auth] Could not create admin Firestore profile.", err);
        }
        await authSdk.signOut(auth);
      } catch (err) {
        // Account may already exist with another password, or sign-up may be
        // unavailable (for example Email/Password is not enabled yet).
        console.warn("[Arcade auth] Could not create admin account.", err);
        try {
          await authSdk.signOut(auth);
        } catch (_) {}
      }
    },

    async submitScore(gameKey, score, level = 0, displayName = null) {
      if (!currentUser) return false;

      const cleanScore = Math.max(0, Math.floor(Number(score) || 0));
      const cleanLevel = Math.max(0, Math.floor(Number(level) || 0));
      const entryRef = dbSdk.doc(db, "leaderboards", gameKey, "entries", currentUser.uid);

      await dbSdk.runTransaction(db, async (tx) => {
        const existing = await tx.get(entryRef);
        if (!existing.exists() || cleanScore > existing.data().score) {
          tx.set(entryRef, {
            username: displayName || currentUser.username,
            score: cleanScore,
            level: cleanLevel,
            updatedAt: dbSdk.serverTimestamp()
          });
        }
      });

      return true;
    },

    async getTop(gameKey, max = 50) {
      const q = dbSdk.query(
        dbSdk.collection(db, "leaderboards", gameKey, "entries"),
        dbSdk.orderBy("score", "desc"),
        dbSdk.limit(max)
      );
      const snap = await dbSdk.getDocs(q);
      return snap.docs.map((d) => ({ uid: d.id, ...d.data() }));
    }
  };
}

// ---------------------------------------------------------------------------
// UI state
// ---------------------------------------------------------------------------
let backend = null;
let signedIn = false;
let currentUser = null;
let mode = "login"; // "login" or "signup"
let busy = true;

// ---------------------------------------------------------------------------
// Leaderboard cache shared with the C++ game via EM_ASM.
// Scores are kept as one best entry per account on each board and survive
// reloads through the active backend (localStorage or Firestore).
// ---------------------------------------------------------------------------
const LEADERBOARD_KEYS = [
  "snake_default",
  "snake_levels",
  "tetris",
  "space_invaders_solo",
  "space_invaders_coop"
];
const leaderboardCache = Object.create(null);
const leaderboardVersions = Object.create(null);

function currentLeaderboardOwnerKey(user) {
  if (!user) return null;
  if (backend && backend.kind === "firebase") return user.uid || null;
  return normalizeUsername(user.username);
}

function cleanLeaderboardEntries(entries) {
  return (Array.isArray(entries) ? entries : [])
    .map((entry) => ({
      uid: entry && entry.uid ? String(entry.uid) : "",
      username: String((entry && entry.username) || ""),
      score: Math.max(0, Math.floor(Number(entry && entry.score) || 0)),
      level: Math.max(0, Math.floor(Number(entry && entry.level) || 0)),
      updatedAt: (entry && entry.updatedAt) || null
    }))
    .filter((entry) => entry.username.length > 0)
    .sort((a, b) => b.score - a.score);
}

function leaderboardEntryKey(entry) {
  if (entry.uid) return `uid:${entry.uid}`;
  return `name:${normalizeUsername(entry.username)}`;
}

// Combine two board snapshots, keeping the higher score for each player.
// Used when a score is submitted while a background refresh is still in
// flight so the optimistic entry and other players' scores are both kept.
function mergeLeaderboardEntries(base, incoming) {
  const byPlayer = new Map();
  cleanLeaderboardEntries(base).forEach((entry) => {
    byPlayer.set(leaderboardEntryKey(entry), entry);
  });
  cleanLeaderboardEntries(incoming).forEach((entry) => {
    const key = leaderboardEntryKey(entry);
    const previous = byPlayer.get(key);
    if (!previous || entry.score > previous.score) {
      byPlayer.set(key, entry);
    }
  });
  return Array.from(byPlayer.values()).sort((a, b) => b.score - a.score);
}

async function refreshLeaderboard(gameKey) {
  if (!backend) return [];
  const version = leaderboardVersions[gameKey] || 0;
  try {
    const entries = cleanLeaderboardEntries(await backend.getTop(gameKey, 50));
    if ((leaderboardVersions[gameKey] || 0) === version) {
      leaderboardCache[gameKey] = entries;
    } else {
      leaderboardCache[gameKey] = mergeLeaderboardEntries(leaderboardCache[gameKey] || [], entries);
    }
    return leaderboardCache[gameKey] || entries;
  } catch (err) {
    console.warn(`[Arcade auth] Could not load leaderboard "${gameKey}".`, err);
    if (!leaderboardCache[gameKey]) leaderboardCache[gameKey] = [];
    return leaderboardCache[gameKey];
  }
}

function refreshKnownLeaderboards() {
  return Promise.all(LEADERBOARD_KEYS.map((gameKey) => refreshLeaderboard(gameKey)));
}

function waitForLeaderboardPrefetch() {
  // Do not leave the login button stuck forever if the network is slow;
  // the refresh keeps running in the background and fills the cache later.
  return Promise.race([
    refreshKnownLeaderboards(),
    new Promise((resolve) => setTimeout(resolve, 4000))
  ]);
}

function cacheBestScore(gameKey, score, level = 0, displayName = null) {
  const owner = currentLeaderboardOwnerKey(currentUser);
  if (!owner) return false;

  const cleanScore = Math.max(0, Math.floor(Number(score) || 0));
  const cleanLevel = Math.max(0, Math.floor(Number(level) || 0));
  const list = (leaderboardCache[gameKey] || []).slice();
  const index = list.findIndex((entry) => entry.uid === owner);
  const existing = index >= 0 ? list[index] : null;
  if (existing && cleanScore <= existing.score) return false;

  const entry = {
    uid: owner,
    username: displayName || (currentUser && currentUser.username) || "Player",
    score: cleanScore,
    level: cleanLevel,
    updatedAt: Date.now()
  };
  if (index >= 0) list[index] = entry;
  else list.push(entry);
  list.sort((a, b) => b.score - a.score);
  leaderboardCache[gameKey] = list;
  leaderboardVersions[gameKey] = (leaderboardVersions[gameKey] || 0) + 1;
  return true;
}

function setMessage(text, tone = "error") {
  messageEl.textContent = text || "";
  messageEl.className = "auth-message" + (text ? ` is-${tone}` : "");
}

function updateLabels() {
  const isSignup = mode === "signup";
  subtitle.textContent = isSignup
    ? "Pick a username and password - no email needed."
    : "Log in before playing - no email needed, just username and password.";
  loginTab.classList.toggle("active", !isSignup);
  loginTab.setAttribute("aria-selected", String(!isSignup));
  switchBtn.classList.toggle("active", isSignup);
  switchBtn.setAttribute("aria-selected", String(isSignup));
  usernameInput.autocomplete = "username";
  passwordInput.autocomplete = isSignup ? "new-password" : "current-password";
  passwordInput.placeholder = isSignup ? "At least 6 characters" : "Your password";
  submitBtn.textContent = busy ? submitBtn.textContent : (isSignup ? "Create Account" : "Log In");
}

function setBusy(nextBusy, busyText) {
  busy = nextBusy;
  usernameInput.disabled = busy;
  passwordInput.disabled = busy;
  submitBtn.disabled = busy;
  loginTab.disabled = busy;
  switchBtn.disabled = busy;
  logoutBtn.disabled = busy;
  submitBtn.textContent = busy
    ? (busyText || "Please wait...")
    : (mode === "signup" ? "Create Account" : "Log In");
}

function setMode(nextMode) {
  mode = nextMode;
  passwordInput.value = "";
  setMessage("");
  switchBtn.classList.remove("attention");
  updateLabels();
  setBusy(busy);
  if (!busy) {
    if (mode === "signup") {
      passwordInput.focus();
    } else {
      usernameInput.focus();
    }
  }
}

function showOverlay() {
  signedIn = false;
  currentUser = null;
  overlay.style.display = "flex";
  overlay.setAttribute("aria-hidden", "false");
  document.body.classList.add("auth-locked");
  logoutBtn.hidden = true;
  if (canvas) canvas.blur();
  if (window.arcadeLoginScene) window.arcadeLoginScene.show();
  setTimeout(() => usernameInput.focus(), 30);
}

async function showSignedIn(user) {
  signedIn = true;
  currentUser = user;
  setMessage("");

  // Load every board before the login overlay disappears so all games show
  // the shared leaderboard (all players' best scores) from the first frame.
  await waitForLeaderboardPrefetch();

  overlay.style.display = "none";
  overlay.setAttribute("aria-hidden", "true");
  document.body.classList.remove("auth-locked");
  logoutBtn.hidden = false;
  logoutBtn.textContent = `Log Out (${user.username})`;
  logoutBtn.title = `Log out ${user.username}`;
  if (canvas) canvas.focus();
  if (window.arcadeLoginScene) window.arcadeLoginScene.hide();

  window.dispatchEvent(new CustomEvent("arcade-auth-changed", {
    detail: { user: { username: user.username, uid: user.uid || null }, backend: backend ? backend.kind : "none" }
  }));
}

// ---------------------------------------------------------------------------
// Error messages
// ---------------------------------------------------------------------------
function loginErrorInfo(err) {
  const code = err && err.code;
  if (["auth/invalid-credential", "auth/invalid-login-credentials",
       "auth/wrong-password", "auth/user-not-found"].includes(code)) {
    return {
      text: "No account found with that username and password. Please create a new account.",
      tone: "warn",
      noAccount: true
    };
  }
  if (code === "auth/too-many-requests") {
    return { text: "Too many attempts. Please wait a moment and try again.", tone: "error" };
  }
  if (code === "auth/network-request-failed") {
    return { text: "Network error. Check your connection and try again.", tone: "error" };
  }
  if (code === "auth/operation-not-allowed") {
    return { text: "Email/Password sign-in is not enabled in the Firebase project.", tone: "error" };
  }
  if (code === "auth/api-key-not-valid.-please-pass-a-valid-api-key." || code === "auth/invalid-api-key") {
    return { text: "Firebase API key is invalid. Check firebase-config.js.", tone: "error" };
  }
  return {
    text: "Could not log in right now. " + ((err && err.message) || "Please try again."),
    tone: "error"
  };
}

function registerErrorInfo(err) {
  const code = err && err.code;
  if (code === "auth/email-already-in-use") {
    return { text: "That username already exists. Please log in instead.", tone: "error" };
  }
  if (code === "auth/weak-password") {
    return { text: "Password must be at least 6 characters.", tone: "error" };
  }
  if (code === "auth/network-request-failed") {
    return { text: "Network error. Check your connection and try again.", tone: "error" };
  }
  if (code === "auth/operation-not-allowed") {
    return { text: "Email/Password sign-in is not enabled in the Firebase project.", tone: "error" };
  }
  return {
    text: "Could not create the account. " + ((err && err.message) || "Please try again."),
    tone: "error"
  };
}

// ---------------------------------------------------------------------------
// Form handling
// ---------------------------------------------------------------------------
form.addEventListener("submit", async (event) => {
  event.preventDefault();
  if (busy || !backend) return;

  const username = normalizeUsername(usernameInput.value);
  const password = passwordInput.value;

  setMessage("");
  switchBtn.classList.remove("attention");

  if (!validUsername(username)) {
    setMessage("Username must be 3-20 lowercase letters, numbers, or _.", "error");
    usernameInput.focus();
    return;
  }
  if (mode === "signup" && password.length < 6) {
    setMessage("Password must be at least 6 characters.", "error");
    passwordInput.focus();
    return;
  }
  if (!password) {
    setMessage("Enter your password.", "error");
    passwordInput.focus();
    return;
  }

  setBusy(true, mode === "signup" ? "Creating account..." : "Logging in...");

  try {
    const user = mode === "signup"
      ? await backend.register(username, password)
      : await backend.login(username, password);

    passwordInput.value = "";
    await showSignedIn(user);
  } catch (err) {
    console.warn("[Arcade auth]", err);
    if (mode === "login") {
      const info = loginErrorInfo(err);
      setMessage(info.text, info.tone);
      if (info.noAccount) {
        switchBtn.classList.add("attention");
      }
    } else {
      const info = registerErrorInfo(err);
      setMessage(info.text, info.tone);
    }
    if (mode === "login") passwordInput.select();
  } finally {
    setBusy(false);
  }
});

loginTab.addEventListener("click", () => {
  if (busy || mode === "login") return;
  setMode("login");
});

switchBtn.addEventListener("click", () => {
  if (busy || mode === "signup") return;
  setMode("signup");
});

logoutBtn.addEventListener("click", async () => {
  if (!backend || logoutBtn.disabled) return;
  logoutBtn.disabled = true;

  // Cover the running game immediately so the canvas/audio cannot flash or
  // glitch while we sign out. The login scene is already on screen before reload.
  mode = "login";
  signedIn = false;
  currentUser = null;
  setMessage("");
  switchBtn.classList.remove("attention");
  updateLabels();
  setBusy(true, "Logging out...");
  overlay.style.display = "flex";
  overlay.setAttribute("aria-hidden", "false");
  document.body.classList.add("auth-locked");
  logoutBtn.hidden = true;
  if (canvas) canvas.blur();
  if (window.arcadeLoginScene) window.arcadeLoginScene.show();

  try {
    await backend.logout();
  } catch (err) {
    console.warn("[Arcade auth] Logout failed.", err);
  }

  // Let the overlay paint. The starfield rocket/stars keep their phase across
  // the reload via sessionStorage, so the scene continues seamlessly.
  await new Promise((resolve) => {
    requestAnimationFrame(() => requestAnimationFrame(resolve));
  });
  window.location.reload();
});

// ---------------------------------------------------------------------------
// Input firewall: the game cannot receive input until login succeeds.
// Events on the login overlay stop at the overlay; events anywhere else are
// swallowed while signed out.
// ---------------------------------------------------------------------------
const BLOCKED_EVENTS = [
  "keydown", "keypress", "keyup",
  "mousedown", "mouseup", "mousemove", "click", "dblclick",
  "touchstart", "touchend", "touchmove", "wheel", "contextmenu"
];

function eventInsideOverlay(event) {
  return event.target instanceof Node && overlay.contains(event.target);
}

BLOCKED_EVENTS.forEach((type) => {
  window.addEventListener(type, (event) => {
    if (!signedIn && !eventInsideOverlay(event)) {
      event.stopImmediatePropagation();
      if (type !== "mousemove") event.preventDefault();
    }
  }, true);
});

// Keep auth typing/clicking from reaching the game's window/document listeners
// while still letting the form inputs receive normal browser input.
BLOCKED_EVENTS.concat(["submit"]).forEach((type) => {
  overlay.addEventListener(type, (event) => {
    event.stopPropagation();
  });
});

// ---------------------------------------------------------------------------
// Public API for the C++ game (via EM_ASM) and leaderboard UI.
// ---------------------------------------------------------------------------
window.arcadeAuth = {
  get currentUser() {
    return signedIn ? currentUser : null;
  },
  get backendKind() {
    return backend ? backend.kind : "none";
  },
  logout() {
    logoutBtn.click();
  }
};

window.arcadeLeaderboard = {
  async submitScore(gameKey, score, level = 0, displayName = null) {
    if (!backend || !signedIn) return false;
    // Update the synchronous cache immediately so the C++ game's game-over
    // screen shows the new best score in the same frame.
    cacheBestScore(gameKey, score, level, displayName);
    try {
      const saved = await backend.submitScore(gameKey, score, level, displayName);
      if (saved) {
        // Reconcile with the stored board without blocking the game.
        refreshLeaderboard(gameKey);
      }
      return saved;
    } catch (err) {
      console.warn(`[Arcade auth] Could not save leaderboard score for "${gameKey}".`, err);
      refreshLeaderboard(gameKey);
      return false;
    }
  },
  async getTop(gameKey, max = 50) {
    if (!backend) return [];
    const entries = cleanLeaderboardEntries(await backend.getTop(gameKey, max));
    leaderboardCache[gameKey] = entries;
    leaderboardVersions[gameKey] = (leaderboardVersions[gameKey] || 0) + 1;
    return entries.slice(0, max);
  },
  getCached(gameKey) {
    return (leaderboardCache[gameKey] || []).slice();
  },
  refresh(gameKey) {
    return refreshLeaderboard(gameKey);
  }
};

// ---------------------------------------------------------------------------
// Startup
// ---------------------------------------------------------------------------
async function startAuth() {
  setBusy(true, "Connecting...");
  updateLabels();

  try {
    if (configIsComplete(firebaseConfig)) {
      backend = await createFirebaseBackend(firebaseConfig);
    } else {
      backend = createLocalTestBackend();
    }
  } catch (err) {
    console.error("[Arcade auth] Backend failed to start.", err);
    backend = null;
    setBusy(false);
    setMessage("Firebase could not start. Check firebase-config.js and your connection.", "error");
    return;
  }

  backendBadge.hidden = false;
  backendBadge.textContent = backend.label;
  backendBadge.classList.toggle("is-test", backend.kind === "local-test");
  hintMode.textContent = backend.kind === "firebase"
    ? "Firebase mode - games use your login name automatically."
    : "Local test mode - accounts stay in this browser. Games use your login name automatically.";
  if (backend.kind === "local-test") {
    console.warn("[Arcade auth] " + backend.label + ". Fill firebase-config.js to use Firebase.");
  }

  try {
    const existing = await backend.restore();
    if (!existing && backend.kind === "firebase" && typeof backend.ensureAdminAccount === "function") {
      try {
        await backend.ensureAdminAccount();
      } catch (err) {
        console.warn("[Arcade auth] Could not prepare admin account.", err);
      }
    }
    if (existing) {
      await showSignedIn(existing);
      setBusy(false);
    } else {
      setBusy(false);
      showOverlay();
    }
  } catch (err) {
    console.error("[Arcade auth] Restore failed.", err);
    setBusy(false);
    showOverlay();
    setMessage("Could not restore the session. Please log in again.", "error");
  }
}

// Keep open sessions fresh so scores from other players appear on the next
// screen refresh and the next game start picks up the latest shared board.
setInterval(() => {
  if (signedIn && backend) refreshKnownLeaderboards();
}, 15000);

// In local test mode every tab shares the same localStorage leaderboards.
// Refresh this tab's cache as soon as another tab saves a score so two tabs
// with two different accounts update each other's boards immediately.
window.addEventListener("storage", (event) => {
  if (!signedIn || !backend || backend.kind !== "local-test") return;
  if (event.key !== TEST_BOARDS_KEY && event.key !== null) return;
  refreshKnownLeaderboards();
});

document.body.classList.add("auth-locked");
updateLabels();
startAuth();
