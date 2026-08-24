package com.silicon.identity;

import android.content.Context;
import android.os.Build;
import java.lang.reflect.Method;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Locale;

public final class SiliconIdentity {
    public static final String[] IMMUTABLE_HARDWARE_PROPERTY_KEYS = new String[]{
        "ro.boot.serialno",
        "ro.serialno",
        "ro.product.board",
        "ro.board.platform",
        "ro.boot.hardware",
        "ro.hardware",
        "ro.product.brand",
        "ro.product.manufacturer",
        "ro.product.model",
        "ro.product.name",
        "ro.product.device"
    };

    public static class HardwarePropertyEntry {
        public final String property_name;
        public final String property_value;
        public HardwarePropertyEntry(String property_name, String property_value) {
            this.property_name = property_name;
            this.property_value = property_value;
        }
    }

    private SiliconIdentity() {
    }

    public static String read_system_property_value(String property_key) {
        try {
            Class<?> system_properties_class = Class.forName("android.os.SystemProperties");
            Method get_method = system_properties_class.getMethod("get", String.class, String.class);
            Object result_object = get_method.invoke(null, property_key, "");
            return (result_object != null) ? ((String) result_object).trim() : "";
        } catch (Throwable ignored_exception) {
            return "";
        }
    }

    public static List<HardwarePropertyEntry> retrieve_raw_hardware_properties() {
        List<HardwarePropertyEntry> property_list = new ArrayList<HardwarePropertyEntry>();
        for (String property_key : IMMUTABLE_HARDWARE_PROPERTY_KEYS) {
            String property_value = read_system_property_value(property_key);
            if (property_value != null && !property_value.isEmpty() && !"unknown".equalsIgnoreCase(property_value)) {
                property_list.add(new HardwarePropertyEntry(property_key, property_value));
            }
        }
        return Collections.unmodifiableList(property_list);
    }

    public static String build_entropy_string(List<HardwarePropertyEntry> property_entries) {
        StringBuilder entropy_accumulator = new StringBuilder();
        for (HardwarePropertyEntry entry : property_entries) {
            entropy_accumulator.append(entry.property_name).append(":").append(entry.property_value).append(";");
        }
        return entropy_accumulator.toString();
    }

    public static String build_entropy_string() {
        return build_entropy_string(retrieve_raw_hardware_properties());
    }

    public static String get_unique_identifier_16_hex(Context context) {
        try {
            String entropy_string = build_entropy_string();
            if (entropy_string.isEmpty()) {
                return "device_" + Build.MODEL.replaceAll("[^a-zA-Z0-9]", "").toLowerCase(Locale.US);
            }
            MessageDigest sha256_message_digest = MessageDigest.getInstance("SHA-256");
            byte[] digest_byte_array = sha256_message_digest.digest(entropy_string.getBytes(StandardCharsets.UTF_8));
            StringBuilder hexadecimal_string_builder = new StringBuilder();
            for (int byte_index = 0; byte_index < 8 && byte_index < digest_byte_array.length; ++byte_index) {
                hexadecimal_string_builder.append(String.format("%02x", digest_byte_array[byte_index]));
            }
            return hexadecimal_string_builder.toString();
        } catch (Throwable throwable_exception) {
            return "device_" + Build.MODEL.replaceAll("[^a-zA-Z0-9]", "").toLowerCase(Locale.US);
        }
    }

    public static String get_unique_identifier_16_hex() {
        return get_unique_identifier_16_hex(null);
    }

    public static String get_unique_identifier_full_sha256(Context context) {
        try {
            String entropy_string = build_entropy_string();
            if (entropy_string.isEmpty()) {
                return "device_" + Build.MODEL.replaceAll("[^a-zA-Z0-9]", "").toLowerCase(Locale.US);
            }
            MessageDigest sha256_message_digest = MessageDigest.getInstance("SHA-256");
            byte[] digest_byte_array = sha256_message_digest.digest(entropy_string.getBytes(StandardCharsets.UTF_8));
            StringBuilder hexadecimal_string_builder = new StringBuilder();
            for (byte current_byte : digest_byte_array) {
                hexadecimal_string_builder.append(String.format("%02x", current_byte));
            }
            return hexadecimal_string_builder.toString();
        } catch (Throwable throwable_exception) {
            return "device_" + Build.MODEL.replaceAll("[^a-zA-Z0-9]", "").toLowerCase(Locale.US);
        }
    }

    public static String get_unique_identifier_full_sha256() {
        return get_unique_identifier_full_sha256(null);
    }
}
