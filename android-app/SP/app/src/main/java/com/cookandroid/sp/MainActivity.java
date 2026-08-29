package com.cookandroid.sp;

import androidx.appcompat.app.AlertDialog;
import androidx.appcompat.app.AppCompatActivity;
import androidx.core.app.ActivityCompat;

import android.Manifest;
import android.app.TimePickerDialog;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothSocket;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.SharedPreferences;
import android.os.Bundle;
import android.preference.PreferenceManager;
import android.util.Log;
import android.view.View;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.EditText;
import android.widget.ListView;
import android.widget.NumberPicker;
import android.widget.TextView;
import android.widget.TimePicker;
import android.widget.Toast;

import java.io.IOException;
import java.lang.reflect.Method;
import java.text.ParseException;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.Locale;
import java.util.Set;
import java.util.TimeZone;
import java.util.UUID;

import static android.content.ContentValues.TAG;

public class MainActivity extends AppCompatActivity {

    UUID BT_MODULE_UUID = UUID.fromString("00001101-0000-1000-8000-00805F9B34FB"); // "random" unique identifier

    BluetoothAdapter btAdapter;
    private final static int REQUEST_ENABLE_BT = 1;

    TextView textStatus;
    Button btnPaired, btnSend, btnAlarmSet, btnTimerSet, btnTimeInterlocking, btnAnalogSetSub, btnAnalogSetAdd, btnDigitalSet;
    ListView listView;

    String setAlarmTime;

    int aH = 6;
    int aM = 30;
    int aS = 0;

    String setTimerTime;

    int tH = 0;
    int tM = 1;
    int tS = 0;

    String setTimeInterlocking;

    int tiH = 0;
    int tiM = 0;
    int tiS = 0;

    String setAnalogTimeSub;

    int analogSubH = 0;
    int analogSubM = 0;
    int analogSubS = 0;

    String setAnalogTimeAdd;

    int analogAddH = 0;
    int analogAddM = 0;
    int analogAddS = 0;

    String setDigitalTime;

    int digitalH = 0;
    int digitalM = 0;
    int digitalS = 0;

    Set<BluetoothDevice> pairedDevices;
    ArrayAdapter<String> btArrayAdapter;
    ArrayList<String> deviceAddressArray;

    BluetoothSocket btSocket = null;
    ConnectedThread connectedThread;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        setContentView(R.layout.activity_main);
        String[] permission_list = {
                Manifest.permission.ACCESS_FINE_LOCATION,
                Manifest.permission.ACCESS_COARSE_LOCATION,
        };
        ActivityCompat.requestPermissions(MainActivity.this, permission_list,  1);

        // Enable bluetooth
        btAdapter = BluetoothAdapter.getDefaultAdapter();
        if (!btAdapter.isEnabled()) {
            Intent enableBtIntent = new Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE);
            startActivityForResult(enableBtIntent, REQUEST_ENABLE_BT);
        }

        // variables
        textStatus = (TextView) findViewById(R.id.text_status);
        btnPaired = (Button) findViewById(R.id.btn_paired);
        btnSend = (Button) findViewById(R.id.btn_send);
        btnAlarmSet = (Button) findViewById(R.id.btn_alarm_set);
        btnTimerSet = (Button) findViewById(R.id.btn_timer_set);
        btnTimeInterlocking = (Button) findViewById(R.id.btn_time_interlocking);
        btnAnalogSetSub = (Button) findViewById(R.id.btn_analog_set_sub);
        btnAnalogSetAdd = (Button) findViewById(R.id.btn_analog_set_add);
        btnDigitalSet = (Button) findViewById(R.id.btn_digital_set);
        listView = (ListView) findViewById(R.id.listview);

        // show paired devices
        btArrayAdapter = new ArrayAdapter<>(this, android.R.layout.simple_list_item_1);
        deviceAddressArray = new ArrayList<>();
        listView.setAdapter(btArrayAdapter);

        listView.setOnItemClickListener(new myOnItemClickListener());
    }

    public void onClickButtonPaired(View view){
        btArrayAdapter.clear();
        if(deviceAddressArray!=null && !deviceAddressArray.isEmpty()){ deviceAddressArray.clear(); }
        pairedDevices = btAdapter.getBondedDevices();
        if (pairedDevices.size() > 0) {
            // There are paired devices. Get the name and address of each paired device.
            for (BluetoothDevice device : pairedDevices) {
                String deviceName = device.getName();
                String deviceHardwareAddress = device.getAddress(); // MAC address
                btArrayAdapter.add(deviceName);
                deviceAddressArray.add(deviceHardwareAddress);
            }
        }
    }

    // Create a BroadcastReceiver for ACTION_FOUND.
    private final BroadcastReceiver receiver = new BroadcastReceiver() {
        public void onReceive(Context context, Intent intent) {
            String action = intent.getAction();
            if (BluetoothDevice.ACTION_FOUND.equals(action)) {
                // Discovery has found a device. Get the BluetoothDevice
                // object and its info from the Intent.
                BluetoothDevice device = intent.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE);
                String deviceName = device.getName();
                String deviceHardwareAddress = device.getAddress(); // MAC address
                btArrayAdapter.add(deviceName);
                deviceAddressArray.add(deviceHardwareAddress);
                btArrayAdapter.notifyDataSetChanged();
            }
        }
    };

    @Override
    protected void onDestroy() {
        super.onDestroy();

        // Don't forget to unregister the ACTION_FOUND receiver.
        unregisterReceiver(receiver);
    }

    public class myOnItemClickListener implements AdapterView.OnItemClickListener {

        @Override
        public void onItemClick(AdapterView<?> parent, View view, int position, long id) {

            textStatus.setText("connecting");
            Toast.makeText(getApplicationContext(), btArrayAdapter.getItem(position), Toast.LENGTH_SHORT).show();

            final String name = btArrayAdapter.getItem(position); // get name
            final String address = deviceAddressArray.get(position); // get address
            boolean flag = true;

            BluetoothDevice device = btAdapter.getRemoteDevice(address);

            // create & connect socket
            try {
                btSocket = createBluetoothSocket(device);
                btSocket.connect();
            } catch (IOException e) {
                flag = false;
                textStatus.setText("connection failed!");
                e.printStackTrace();
            }

            if(flag){
                textStatus.setText("connected to " + name);
                connectedThread = new ConnectedThread(btSocket);
                connectedThread.start();
            }

        }
    }

    private BluetoothSocket createBluetoothSocket(BluetoothDevice device) throws IOException {
        try {
            final Method m = device.getClass().getMethod("createInsecureRfcommSocketToServiceRecord", UUID.class);
            return (BluetoothSocket) m.invoke(device, BT_MODULE_UUID);
        } catch (Exception e) {
            Log.e(TAG, "Could not create Insecure RFComm Connection",e);
        }
        return  device.createRfcommSocketToServiceRecord(BT_MODULE_UUID);
    }

    // https://popcorn16.tistory.com/192

    public void onClickButtonTimeUpdate(View view) throws ParseException {
        long now = System.currentTimeMillis();

        Date date = new Date(now);

        SimpleDateFormat dateFormat = new SimpleDateFormat("HH:mm:ss", Locale.KOREAN);
        dateFormat.setTimeZone(TimeZone.getTimeZone("Asia/Seoul"));

        String getTime = dateFormat.format(date);

        String[] arr = getTime.split(":");

        int a = Integer.parseInt(arr[0]);
        int b = Integer.parseInt(arr[1]);
        int c = Integer.parseInt(arr[2]);

        byte[] bArr = {0x5F, 0x5D, 0x10, (byte)a, (byte)b, (byte)c, 0x0D, 0x0A};
        if(connectedThread!=null){ connectedThread.writeByte(bArr); }
        else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }
    }

    public void onClickButtonAlarmSet(View view){
        TimePickerDialog timePickerDialog = new TimePickerDialog(this, new TimePickerDialog.OnTimeSetListener() {
            @Override
            public void onTimeSet(TimePicker timePicker, int i, int i1) {
                setAlarmTime = String.format("%02d:%02d:00", i, i1);
                aH = i;
                aM = i1;
                aS = 0;
                btnAlarmSet.setText(String.format("ALARM\n" + setAlarmTime));
                byte[] bArr = {0x5F, 0x5D, 0x20, (byte)aH, (byte)aM, (byte)aS, 0x0D, 0x0A};
                if(connectedThread!=null){ connectedThread.writeByte(bArr); }
                else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }
            }
        }, aH, aM, false);
        timePickerDialog.show();
    }

    public void onClickButtonTimerSet(View v){
        View view = View.inflate(MainActivity.this, R.layout.time_dialog, null);
        final NumberPicker numberPickerHour = view.findViewById(R.id.numpicker_hours);
        numberPickerHour.setMaxValue(23);

        final NumberPicker numberPickerMinutes = view.findViewById(R.id.numpicker_minutes);
        numberPickerMinutes.setMaxValue(59);

        final NumberPicker numberPickerSeconds = view.findViewById(R.id.numpicker_seconds);
        numberPickerSeconds.setMaxValue(59);

        Button cancel = view.findViewById(R.id.cancel);
        Button ok = view.findViewById(R.id.ok);
        AlertDialog.Builder builder = new AlertDialog.Builder(MainActivity.this);
        builder.setView(view);
        final AlertDialog alertDialog = builder.create();
        cancel.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                alertDialog.dismiss();
            }
        });
        ok.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                setTimerTime = (numberPickerHour.getValue() + ":" + numberPickerMinutes.getValue() + ":" + numberPickerSeconds.getValue());

                String[] arr = setTimerTime.split(":");

                tH = Integer.parseInt(arr[0]);
                tM = Integer.parseInt(arr[1]);
                tS = Integer.parseInt(arr[2]);

                byte[] bArr = {0x5F, 0x5D, 0x30, (byte)tH, (byte)tM, (byte)tS, 0x0D, 0x0A};
                if(connectedThread!=null){ connectedThread.writeByte(bArr); }
                else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }

                alertDialog.dismiss();
            }
        });
        alertDialog.show();
    }

    public void onClickButtonAnalogSub(View v){
        View view = View.inflate(MainActivity.this, R.layout.time_dialog, null);
        final NumberPicker numberPickerHour = view.findViewById(R.id.numpicker_hours);
        numberPickerHour.setMaxValue(23);

        final NumberPicker numberPickerMinutes = view.findViewById(R.id.numpicker_minutes);
        numberPickerMinutes.setMaxValue(59);

        final NumberPicker numberPickerSeconds = view.findViewById(R.id.numpicker_seconds);
        numberPickerSeconds.setMaxValue(59);

        Button cancel = view.findViewById(R.id.cancel);
        Button ok = view.findViewById(R.id.ok);
        AlertDialog.Builder builder = new AlertDialog.Builder(MainActivity.this);
        builder.setView(view);
        final AlertDialog alertDialog = builder.create();
        cancel.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                alertDialog.dismiss();
            }
        });
        ok.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                setAnalogTimeSub = (numberPickerHour.getValue() + ":" + numberPickerMinutes.getValue() + ":" + numberPickerSeconds.getValue());

                String[] arr = setAnalogTimeSub.split(":");

                analogSubH = Integer.parseInt(arr[0]);
                analogSubM = Integer.parseInt(arr[1]);
                analogSubS = Integer.parseInt(arr[2]);

                byte[] bArr = {0x5F, 0x5D, 0x50, (byte)analogSubH, (byte)analogSubM, (byte)analogSubS, 0x0D, 0x0A};
                if(connectedThread!=null){ connectedThread.writeByte(bArr); }
                else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }

                alertDialog.dismiss();
            }
        });
        alertDialog.show();
    }

    public void onClickButtonAnalogAdd(View v){
        View view = View.inflate(MainActivity.this, R.layout.time_dialog, null);
        final NumberPicker numberPickerHour = view.findViewById(R.id.numpicker_hours);
        numberPickerHour.setMaxValue(23);

        final NumberPicker numberPickerMinutes = view.findViewById(R.id.numpicker_minutes);
        numberPickerMinutes.setMaxValue(59);

        final NumberPicker numberPickerSeconds = view.findViewById(R.id.numpicker_seconds);
        numberPickerSeconds.setMaxValue(59);

        Button cancel = view.findViewById(R.id.cancel);
        Button ok = view.findViewById(R.id.ok);
        AlertDialog.Builder builder = new AlertDialog.Builder(MainActivity.this);
        builder.setView(view);
        final AlertDialog alertDialog = builder.create();
        cancel.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                alertDialog.dismiss();
            }
        });
        ok.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                setAnalogTimeAdd = (numberPickerHour.getValue() + ":" + numberPickerMinutes.getValue() + ":" + numberPickerSeconds.getValue());

                String[] arr = setAnalogTimeAdd.split(":");

                analogAddH = Integer.parseInt(arr[0]);
                analogAddM = Integer.parseInt(arr[1]);
                analogAddS = Integer.parseInt(arr[2]);

                byte[] bArr = {0x5F, 0x5D, 0x60, (byte)analogAddH, (byte)analogAddM, (byte)analogAddS, 0x0D, 0x0A};
                if(connectedThread!=null){ connectedThread.writeByte(bArr); }
                else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }

                alertDialog.dismiss();
            }
        });
        alertDialog.show();
    }

    public void onClickButtonDigital(View v){
        View view = View.inflate(MainActivity.this, R.layout.time_dialog, null);
        final NumberPicker numberPickerHour = view.findViewById(R.id.numpicker_hours);
        numberPickerHour.setMaxValue(23);

        final NumberPicker numberPickerMinutes = view.findViewById(R.id.numpicker_minutes);
        numberPickerMinutes.setMaxValue(59);

        final NumberPicker numberPickerSeconds = view.findViewById(R.id.numpicker_seconds);
        numberPickerSeconds.setMaxValue(59);

        Button cancel = view.findViewById(R.id.cancel);
        Button ok = view.findViewById(R.id.ok);
        AlertDialog.Builder builder = new AlertDialog.Builder(MainActivity.this);
        builder.setView(view);
        final AlertDialog alertDialog = builder.create();
        cancel.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                alertDialog.dismiss();
            }
        });
        ok.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                setDigitalTime = (numberPickerHour.getValue() + ":" + numberPickerMinutes.getValue() + ":" + numberPickerSeconds.getValue());

                String[] arr = setDigitalTime.split(":");

                digitalH = Integer.parseInt(arr[0]);
                digitalM = Integer.parseInt(arr[1]);
                digitalS = Integer.parseInt(arr[2]);

                byte[] bArr = {0x5F, 0x5D, 0x70, (byte)digitalH, (byte)digitalM, (byte)digitalS, 0x0D, 0x0A};
                if(connectedThread!=null){ connectedThread.writeByte(bArr); }
                else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }

                alertDialog.dismiss();
            }
        });
        alertDialog.show();
    }

    public void onClickButtonTimeInterlocking(View v){
        View view = View.inflate(MainActivity.this, R.layout.time_dialog, null);
        final NumberPicker numberPickerHour = view.findViewById(R.id.numpicker_hours);
        numberPickerHour.setMaxValue(23);

        final NumberPicker numberPickerMinutes = view.findViewById(R.id.numpicker_minutes);
        numberPickerMinutes.setMaxValue(59);

        final NumberPicker numberPickerSeconds = view.findViewById(R.id.numpicker_seconds);
        numberPickerSeconds.setMaxValue(59);

        Button cancel = view.findViewById(R.id.cancel);
        Button ok = view.findViewById(R.id.ok);
        AlertDialog.Builder builder = new AlertDialog.Builder(MainActivity.this);
        builder.setView(view);
        final AlertDialog alertDialog = builder.create();
        cancel.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                alertDialog.dismiss();
            }
        });
        ok.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                setTimeInterlocking = (numberPickerHour.getValue() + ":" + numberPickerMinutes.getValue() + ":" + numberPickerSeconds.getValue());

                String[] arr = setTimeInterlocking.split(":");

                tiH = Integer.parseInt(arr[0]);
                tiM = Integer.parseInt(arr[1]);
                tiS = Integer.parseInt(arr[2]);

                byte[] bArr = {0x5F, 0x5D, 0x40, (byte)tiH, (byte)tiM, (byte)tiS, 0x0D, 0x0A};
                if(connectedThread!=null){ connectedThread.writeByte(bArr); }
                else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }

                alertDialog.dismiss();
            }
        });
        alertDialog.show();
    }

    public void onClickButtonIN8(View view){
        byte[] bArr = {0x5F, 0x5D, 0x07, 0x0D, 0x0A};
        if(connectedThread!=null){ connectedThread.writeByte(bArr); }
        else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }
    }

    public void onClickButtonIN15(View view){
        byte[] bArr = {0x5F, 0x5D, 0x08, 0x0D, 0x0A};
        if(connectedThread!=null){ connectedThread.writeByte(bArr); }
        else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }
    }

    public void onClickButtonAlarm(View view){
        byte[] bArr = {0x5F, 0x5D, 0x01, 0x0D, 0x0A};
        if(connectedThread!=null){ connectedThread.writeByte(bArr); }
        else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }
    }

    public void onClickButtonTimer(View view){
        byte[] bArr = {0x5F, 0x5D, 0x02, 0x0D, 0x0A};
        if(connectedThread!=null){ connectedThread.writeByte(bArr); }
        else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }
    }

    public void onClickButtonStopwatch(View view){
        byte[] bArr = {0x5F, 0x5D, 0x03, 0x0D, 0x0A};
        if(connectedThread!=null){ connectedThread.writeByte(bArr); }
        else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }
    }

    public void onClickButtonWorldTimeSub(View view){
        byte[] bArr = {0x5F, 0x5D, 0x04, 0x0D, 0x0A};
        if(connectedThread!=null){ connectedThread.writeByte(bArr); }
        else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }
    }

    public void onClickButtonWorldTime(View view){
        byte[] bArr = {0x5F, 0x5D, 0x05, 0x0D, 0x0A};
        if(connectedThread!=null){ connectedThread.writeByte(bArr); }
        else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }
    }

    public void onClickButtonWorldTimeAdd(View view){
        byte[] bArr = {0x5F, 0x5D, 0x06, 0x0D, 0x0A};
        if(connectedThread!=null){ connectedThread.writeByte(bArr); }
        else{ Toast.makeText(getApplicationContext(), "sent:" +  String.format("%02x", bArr), Toast.LENGTH_SHORT).show();   }
    }
}
