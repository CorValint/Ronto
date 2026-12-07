package hu.ronto.app;

import android.app.Activity;
import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;
import android.provider.MediaStore;
import android.provider.OpenableColumns;
import android.util.Base64;
import androidx.activity.result.ActivityResult;
import androidx.core.content.FileProvider;
import com.getcapacitor.JSArray;
import com.getcapacitor.JSObject;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.ActivityCallback;
import com.getcapacitor.annotation.CapacitorPlugin;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;

/** Receives shared images, folder picker (SAF), saving to Pictures/... or the chosen folder, sharing out. */
@CapacitorPlugin(name = "Ronto")
public class RontoPlugin extends Plugin {
    private static final String BAD = "[\\\\/:*?\"<>|]";
    private final List<JSObject> pending = new ArrayList<>();

    @Override
    public void load() {
        collect(getActivity().getIntent());
    }

    @Override
    protected void handleOnNewIntent(Intent intent) {
        super.handleOnNewIntent(intent);
        collect(intent);
    }

    private String displayName(Uri uri, String fallback) {
        try (Cursor c = getContext().getContentResolver().query(uri, null, null, null, null)) {
            if (c != null && c.moveToFirst()) {
                int i = c.getColumnIndex(OpenableColumns.DISPLAY_NAME);
                if (i >= 0 && c.getString(i) != null) return c.getString(i);
            }
        } catch (Exception ignored) {
        }
        return fallback;
    }

    private void copy(InputStream in, File out) throws Exception {
        try (InputStream is = in; OutputStream os = new FileOutputStream(out)) {
            byte[] buf = new byte[65536];
            int n;
            while ((n = is.read(buf)) > 0) os.write(buf, 0, n);
        }
    }

    private synchronized void collect(Intent intent) {
        if (intent == null) return;
        String action = intent.getAction();
        List<Uri> uris = new ArrayList<>();
        if (Intent.ACTION_SEND.equals(action)) {
            Uri u = intent.getParcelableExtra(Intent.EXTRA_STREAM);
            if (u != null) uris.add(u);
        } else if (Intent.ACTION_SEND_MULTIPLE.equals(action)) {
            ArrayList<Uri> l = intent.getParcelableArrayListExtra(Intent.EXTRA_STREAM);
            if (l != null) uris.addAll(l);
        }
        for (Uri u : uris) {
            try {
                pending.add(copyToCache(u));
            } catch (Exception ignored) {
            }
        }
    }

    private JSObject copyToCache(Uri uri) throws Exception {
        ContentResolver cr = getContext().getContentResolver();
        String name = displayName(uri, "image").replaceAll(BAD, "_");
        File dir = new File(getContext().getCacheDir(), "shared");
        dir.mkdirs();
        File out = new File(dir, System.nanoTime() + "_" + name);
        copy(cr.openInputStream(uri), out);
        String type = cr.getType(uri);
        JSObject o = new JSObject();
        o.put("path", out.getAbsolutePath());
        o.put("name", name);
        o.put("type", type == null ? "" : type);
        return o;
    }

    @PluginMethod
    public void getShared(PluginCall call) {
        JSArray arr = new JSArray();
        synchronized (this) {
            for (JSObject o : pending) arr.put(o);
            pending.clear();
        }
        JSObject r = new JSObject();
        r.put("files", arr);
        call.resolve(r);
    }

    /** Opens the system folder picker (Storage Access Framework). */
    @PluginMethod
    public void pickFolder(PluginCall call) {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
        i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION
                | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION | Intent.FLAG_GRANT_PREFIX_URI_PERMISSION);
        startActivityForResult(call, i, "pickFolderResult");
    }

    @ActivityCallback
    private void pickFolderResult(PluginCall call, ActivityResult result) {
        if (call == null) return;
        if (result.getResultCode() != Activity.RESULT_OK || result.getData() == null || result.getData().getData() == null) {
            call.reject("canceled");
            return;
        }
        Uri uri = result.getData().getData();
        try {
            getContext().getContentResolver().takePersistableUriPermission(uri,
                    Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION);
        } catch (Exception ignored) {
        }
        String docId = DocumentsContract.getTreeDocumentId(uri);
        String label = docId;
        int c = docId.indexOf(':');
        if (c >= 0) {
            String vol = docId.substring(0, c);
            String path = docId.substring(c + 1);
            label = ("primary".equals(vol) ? "" : vol + ":") + (path.isEmpty() ? "/" : path);
        }
        JSObject r = new JSObject();
        r.put("uri", uri.toString());
        r.put("label", label);
        call.resolve(r);
    }

    @PluginMethod
    public void saveImage(PluginCall call) {
        try {
            String data = call.getString("data");
            String name = call.getString("name");
            String mime = call.getString("mime", "image/jpeg");
            String folder = call.getString("folder", "Pictures/Ronto");
            String tree = call.getString("treeUri", "");
            if (data == null || name == null) {
                call.reject("missing data or name");
                return;
            }
            name = name.replaceAll(BAD, "_");
            byte[] bytes = Base64.decode(data, Base64.DEFAULT);
            ContentResolver cr = getContext().getContentResolver();
            JSObject r = new JSObject();

            if (tree != null && !tree.isEmpty()) {
                // into the folder chosen by the user
                Uri treeUri = Uri.parse(tree);
                Uri parent = DocumentsContract.buildDocumentUriUsingTree(treeUri, DocumentsContract.getTreeDocumentId(treeUri));
                Uri doc = DocumentsContract.createDocument(cr, parent, mime, name);
                if (doc == null) {
                    call.reject("cannot create file in the chosen folder");
                    return;
                }
                try (OutputStream os = cr.openOutputStream(doc)) {
                    os.write(bytes);
                }
                r.put("uri", doc.toString());
            } else {
                // Pictures/... (shows up in the gallery, no permission needed)
                folder = folder.replace('\\', '/').replaceAll("\\.\\.+", "").replaceAll("^/+|/+$", "");
                if (!(folder.startsWith("Pictures") || folder.startsWith("DCIM"))) folder = "Pictures/" + folder;
                ContentValues v = new ContentValues();
                v.put(MediaStore.Images.Media.DISPLAY_NAME, name);
                v.put(MediaStore.Images.Media.MIME_TYPE, mime);
                v.put(MediaStore.Images.Media.RELATIVE_PATH, folder);
                v.put(MediaStore.Images.Media.IS_PENDING, 1);
                Uri uri = cr.insert(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, v);
                if (uri == null) {
                    call.reject("insert failed");
                    return;
                }
                try (OutputStream os = cr.openOutputStream(uri)) {
                    os.write(bytes);
                }
                v.clear();
                v.put(MediaStore.Images.Media.IS_PENDING, 0);
                cr.update(uri, v, null, null);
                r.put("uri", uri.toString());
            }
            call.resolve(r);
        } catch (Exception e) {
            call.reject("save failed: " + e.getMessage());
        }
    }

    /** Copies the saved images to the cache and shares them through FileProvider (works from any save location). */
    @PluginMethod
    public void shareImages(PluginCall call) {
        try {
            JSArray arr = call.getArray("uris");
            ContentResolver cr = getContext().getContentResolver();
            File dir = new File(getContext().getCacheDir(), "outgoing");
            dir.mkdirs();
            File[] old = dir.listFiles();
            if (old != null) for (File f : old) f.delete();

            ArrayList<Uri> list = new ArrayList<>();
            for (int i = 0; i < arr.length(); i++) {
                Uri u = Uri.parse(arr.getString(i));
                String name = displayName(u, "image" + i + ".jpg").replaceAll(BAD, "_");
                File out = new File(dir, i + "_" + name);
                copy(cr.openInputStream(u), out);
                list.add(FileProvider.getUriForFile(getContext(), getContext().getPackageName() + ".fileprovider", out));
            }
            if (list.isEmpty()) {
                call.resolve();
                return;
            }
            Intent send = new Intent(list.size() > 1 ? Intent.ACTION_SEND_MULTIPLE : Intent.ACTION_SEND);
            send.setType("image/*");
            if (list.size() > 1) send.putParcelableArrayListExtra(Intent.EXTRA_STREAM, list);
            else send.putExtra(Intent.EXTRA_STREAM, list.get(0));
            send.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            Intent chooser = Intent.createChooser(send, null);
            chooser.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            getActivity().startActivity(chooser);
            call.resolve();
        } catch (Exception e) {
            call.reject("share failed: " + e.getMessage());
        }
    }
}
