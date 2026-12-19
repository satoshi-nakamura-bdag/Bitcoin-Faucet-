package org.btcn.network;

import android.app.Activity;
import android.os.Bundle;
import android.view.Gravity;
import android.widget.LinearLayout;
import android.widget.TextView;

public final class MainActivity extends Activity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER);
        root.setPadding(32, 32, 32, 32);

        TextView title = new TextView(this);
        title.setText("Bitcoin Network");
        title.setTextSize(28);
        title.setGravity(Gravity.CENTER);

        TextView ticker = new TextView(this);
        ticker.setText("BTCN");
        ticker.setTextSize(20);
        ticker.setGravity(Gravity.CENTER);

        TextView status = new TextView(this);
        status.setText("Application shell — network connection is not configured.");
        status.setTextSize(14);
        status.setGravity(Gravity.CENTER);

        root.addView(title);
        root.addView(ticker);
        root.addView(status);
        setContentView(root);
    }
}
