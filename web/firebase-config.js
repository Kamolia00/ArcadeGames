// Firebase web configuration.
//
// 1. Create a Firebase project and add a Web app in the Firebase console.
// 2. Copy the Web app config values below (replace every REPLACE_WITH_...).
// 3. Enable Authentication -> Sign-in method -> Email/Password.
// 4. Create a Firestore database and publish firebase/firestore.rules.
//
// Until the placeholders are replaced, the web build runs in LOCAL TEST MODE:
// accounts are kept only in this browser's localStorage so the login /
// create-account flow can be tested without touching the cloud.
window.ARCADE_FIREBASE_CONFIG = {
  apiKey: "REPLACE_WITH_WEB_API_KEY",
  authDomain: "REPLACE_WITH_PROJECT_ID.firebaseapp.com",
  projectId: "REPLACE_WITH_PROJECT_ID",
  storageBucket: "REPLACE_WITH_PROJECT_ID.appspot.com",
  messagingSenderId: "REPLACE_WITH_SENDER_ID",
  appId: "REPLACE_WITH_APP_ID"
};
