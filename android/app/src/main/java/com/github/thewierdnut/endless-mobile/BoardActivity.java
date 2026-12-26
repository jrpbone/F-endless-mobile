package com.github.thewierdnut.endless_mobile;

import android.annotation.TargetApi;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.DialogInterface;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.webkit.ConsoleMessage;
import android.webkit.JavascriptInterface;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.util.HashMap;
import java.util.Map;

/**
 * The battle that is fought when the player boards a disabled ship. It is a web page
 * that is stored in the assets, and it needs no internet. ESActivity says which ships
 * are fighting, and the page hands back how the battle ended.
 */
public class BoardActivity extends Activity
{
    private static final String TAG = "ES-Battle";
    // This address does not exist. Every request to it is answered from the assets.
    private static final String HOST = "battle.local";
    private static final String FOLDER = "battle/";

    private WebView web;
    private boolean finished = false;

    @Override
    protected void onCreate(Bundle state)
    {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (ESActivity.battleRequest == null)
        {
            // The game itself was closed in the meantime, so nobody is waiting for this battle.
            finish();
            return;
        }
        // If it never gets ready, do not keep the player in a loop.
        if (++ESActivity.battleTries > 2)
        {
            done("result error\nwhy \"it did not open\"\n");
            return;
        }

        try
        {
            web = new WebView(this);
        }
        catch (RuntimeException e)
        {
            // There is no web view on this device, or it is being updated right now.
            Log.e(TAG, "No web view", e);
            done("result error\nwhy \"no web view\"\n");
            return;
        }
        web.setBackgroundColor(0xff000000);
        web.setOverScrollMode(View.OVER_SCROLL_NEVER);
        web.setHapticFeedbackEnabled(false);
        // A long press must not select text: the player holds buttons all the time.
        web.setLongClickable(true);
        web.setOnLongClickListener(new View.OnLongClickListener()
        {
            @Override
            public boolean onLongClick(View v) { return true; }
        });

        WebSettings settings = web.getSettings();
        settings.setJavaScriptEnabled(true);
        settings.setDomStorageEnabled(true);
        settings.setMediaPlaybackRequiresUserGesture(false);
        settings.setAllowFileAccess(false);
        settings.setAllowContentAccess(false);
        settings.setSupportZoom(false);
        settings.setTextZoom(100);

        web.addJavascriptInterface(new Bridge(), "ESGame");
        web.setWebViewClient(new Client());
        web.setWebChromeClient(new WebChromeClient()
        {
            @Override
            public boolean onConsoleMessage(ConsoleMessage m)
            {
                Log.i(TAG, m.message() + " (" + m.sourceId() + ":" + m.lineNumber() + ")");
                return true;
            }
        });
        setContentView(web, new ViewGroup.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        hideBars();
        web.loadUrl("https://" + HOST + "/index.html");
    }

    private void hideBars()
    {
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
            | View.SYSTEM_UI_FLAG_FULLSCREEN
            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
            | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus)
    {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus)
            hideBars();
    }

    @Override
    protected void onPause()
    {
        // The page notices that it is hidden, and pauses the battle.
        if (web != null)
            web.onPause();
        super.onPause();
    }

    @Override
    protected void onResume()
    {
        super.onResume();
        if (web != null)
            web.onResume();
    }

    @Override
    protected void onDestroy()
    {
        if (web != null)
        {
            ViewGroup parent = (ViewGroup)web.getParent();
            if (parent != null)
                parent.removeView(web);
            web.destroy();
            web = null;
        }
        super.onDestroy();
    }

    // The back button pauses the battle, and pressing it again continues.
    @Override
    public void onBackPressed()
    {
        if (web == null)
            return;
        // If the battle is stuck it does not answer, and then the player can still leave.
        final boolean[] answered = new boolean[1];
        web.evaluateJavascript("window.ESBack&&ESBack()", new ValueCallback<String>()
        {
            @Override
            public void onReceiveValue(String value) { answered[0] = true; }
        });
        web.postDelayed(new Runnable()
        {
            @Override
            public void run()
            {
                if (!answered[0] && !finished && !isFinishing())
                    askToLeave();
            }
        }, 3000);
    }

    private void askToLeave()
    {
        new AlertDialog.Builder(this)
            .setMessage("The battle does not react anymore. Go back to space?")
            .setPositiveButton("Go back", new DialogInterface.OnClickListener()
            {
                @Override
                public void onClick(DialogInterface dialog, int which)
                {
                    // The stuck page would still be there in the next battle.
                    if (web != null && Build.VERSION.SDK_INT >= 29 && web.getWebViewRenderProcess() != null)
                        web.getWebViewRenderProcess().terminate();
                    done("result error\nwhy \"it stopped reacting\"\n");
                }
            })
            .setNegativeButton("Wait", null)
            .show();
    }

    // The battle is over. Hand over the result, and go back to space.
    private void done(final String result)
    {
        if (finished)
            return;
        finished = true;
        ESActivity.battleResult = result;
        finish();
    }

    // What the page can ask for.
    private class Bridge
    {
        @JavascriptInterface
        public String request()
        {
            String request = ESActivity.battleRequest;
            return request == null ? "null" : request;
        }

        // The ships are loaded and the player can walk.
        @JavascriptInterface
        public void ready()
        {
            ESActivity.battleTries = 0;
        }

        // A checkpoint. If the page is closed by Android, the next one goes on from there.
        @JavascriptInterface
        public void save(String text)
        {
            ESActivity.battleSave = text == null ? "" : text;
        }

        @JavascriptInterface
        public String load()
        {
            String save = ESActivity.battleSave;
            return save == null ? "" : save;
        }

        @JavascriptInterface
        public void finish(final String result)
        {
            runOnUiThread(new Runnable()
            {
                @Override
                public void run() { done(result); }
            });
        }
    }

    private class Client extends WebViewClient
    {
        @Override
        public WebResourceResponse shouldInterceptRequest(WebView view, WebResourceRequest request)
        {
            Uri uri = request.getUrl();
            if (!HOST.equals(uri.getHost()))
                return null;
            String path = uri.getPath();
            if (path == null || path.contains(".."))
                return missing();
            try
            {
                Map<String, String> headers = new HashMap<>();
                headers.put("Cache-Control", "no-store");
                return new WebResourceResponse(type(path), path.endsWith(".html") ? "utf-8" : null, 200, "OK",
                    headers, getAssets().open(FOLDER + path.substring(1)));
            }
            catch (IOException e)
            {
                Log.w(TAG, "Missing " + path);
                return missing();
            }
        }

        // Links in the credits open in the browser.
        @Override
        public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request)
        {
            Uri uri = request.getUrl();
            if (HOST.equals(uri.getHost()))
                return false;
            try
            {
                startActivity(new Intent(Intent.ACTION_VIEW, uri));
            }
            catch (RuntimeException e)
            {
                Log.w(TAG, "No browser for " + uri);
            }
            return true;
        }

        // The page crashed or ran out of memory. Without this, Android would close the whole game.
        @TargetApi(Build.VERSION_CODES.O)
        @Override
        public boolean onRenderProcessGone(WebView view, RenderProcessGoneDetail detail)
        {
            Log.e(TAG, "The battle stopped, crashed: " + detail.didCrash());
            // The game itself is still there, so open the battle again. It goes on from the
            // last checkpoint, or starts again on a small ship.
            if (!finished && ESActivity.battleRequest != null && ++ESActivity.battleCrashes <= 2)
            {
                finished = true;
                finish();
                return true;
            }
            done("result error\nwhy \"" + (detail.didCrash() ? "it crashed" : "out of memory") + "\"\n");
            return true;
        }

        private WebResourceResponse missing()
        {
            return new WebResourceResponse("text/plain", "utf-8", 404, "Not Found",
                new HashMap<String, String>(), new ByteArrayInputStream(new byte[0]));
        }

        private String type(String path)
        {
            if (path.endsWith(".html"))
                return "text/html";
            if (path.endsWith(".js"))
                return "text/javascript";
            if (path.endsWith(".json"))
                return "application/json";
            if (path.endsWith(".jpg"))
                return "image/jpeg";
            if (path.endsWith(".png"))
                return "image/png";
            if (path.endsWith(".mp3"))
                return "audio/mpeg";
            if (path.endsWith(".woff2"))
                return "font/woff2";
            return "application/octet-stream";
        }
    }
}
