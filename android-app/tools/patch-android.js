// Runs after `npx cap add android`: installs the native plugin, the share targets,
// the shared translations and sets the minimum Android version (10).
const fs = require('fs'), path = require('path');
const root = path.join(__dirname, '..');
const a = path.join(root, 'android');
const pkgDir = path.join(a, 'app/src/main/java/hu/ronto/app');
fs.mkdirSync(pkgDir, { recursive: true });
for (const f of ['MainActivity.java', 'RontoPlugin.java'])
  fs.copyFileSync(path.join(root, 'android-src', f), path.join(pkgDir, f));

// translations are shared with the desktop app (single source of truth)
fs.copyFileSync(path.join(root, '..', 'i18n', 'strings.json'), path.join(root, 'www', 'strings.json'));

const mf = path.join(a, 'app/src/main/AndroidManifest.xml');
let x = fs.readFileSync(mf, 'utf8');
const filt = ['SEND', 'SEND_MULTIPLE'].map((n) => `
            <intent-filter>
                <action android:name="android.intent.action.${n}" />
                <category android:name="android.intent.category.DEFAULT" />
                <data android:mimeType="image/*" />
            </intent-filter>`).join('');
if (!x.includes('SEND_MULTIPLE')) x = x.replace('</activity>', filt + '\n        </activity>');
fs.writeFileSync(mf, x);

const vg = path.join(a, 'variables.gradle');
fs.writeFileSync(vg, fs.readFileSync(vg, 'utf8').replace(/minSdkVersion\s*=\s*\d+/, 'minSdkVersion = 29'));
console.log('android patch ok');
