#!/usr/bin/env python3
"""
ESP32 Camera HTTPS Upload Test Server

This Flask server receives JPEG images from ESP32 camera via HTTPS POST requests.
Images are saved with timestamps in the 'uploads' directory.
"""

from flask import Flask, request, jsonify
import datetime
import os
import sys

app = Flask(__name__)

# Upload directory
UPLOAD_DIR = 'uploads'

@app.route('/upload', methods=['POST'])
def upload():
    """
    Handle image upload from ESP32 camera
    Expects raw JPEG data in the request body
    """
    try:
        # Get the raw image data from request body
        image_data = request.data

        if not image_data:
            return jsonify({
                'status': 'error',
                'message': 'No image data received'
            }), 400

        # Generate filename with timestamp
        timestamp = datetime.datetime.now().strftime('%Y%m%d_%H%M%S')
        filename = f'esp32_image_{timestamp}.jpg'
        filepath = os.path.join(UPLOAD_DIR, filename)

        # Save the image
        with open(filepath, 'wb') as f:
            f.write(image_data)

        # Log the upload
        print(f'[{datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")}] '
              f'Image saved: {filename} ({len(image_data):,} bytes)')

        return jsonify({
            'status': 'success',
            'filename': filename,
            'size': len(image_data)
        }), 200

    except Exception as e:
        print(f'Error saving image: {str(e)}', file=sys.stderr)
        return jsonify({
            'status': 'error',
            'message': str(e)
        }), 500

@app.route('/', methods=['GET'])
def index():
    """
    Display server info and uploaded images
    """
    files = []
    if os.path.exists(UPLOAD_DIR):
        files = sorted(os.listdir(UPLOAD_DIR), reverse=True)

    return f"""
    <html>
    <head>
        <title>ESP32 Camera Upload Server</title>
        <style>
            body {{ font-family: Arial, sans-serif; margin: 40px; }}
            h1 {{ color: #333; }}
            .info {{ background: #f0f0f0; padding: 15px; border-radius: 5px; }}
            .images {{ margin-top: 20px; }}
            .image-item {{ margin: 10px 0; }}
        </style>
    </head>
    <body>
        <h1>ESP32 Camera HTTPS Upload Server</h1>
        <div class="info">
            <p><strong>Upload Endpoint:</strong> POST /upload</p>
            <p><strong>Content-Type:</strong> image/jpeg</p>
            <p><strong>Uploaded Images:</strong> {len(files)}</p>
        </div>
        <div class="images">
            <h2>Recent Uploads</h2>
            {"".join([f'<div class="image-item">{f}</div>' for f in files[:20]])}
        </div>
    </body>
    </html>
    """

if __name__ == '__main__':
    # Create uploads directory if it doesn't exist
    os.makedirs(UPLOAD_DIR, exist_ok=True)

    print("="*60)
    print("ESP32 Camera HTTPS Upload Test Server")
    print("="*60)
    print(f"Upload directory: {os.path.abspath(UPLOAD_DIR)}")
    print("\nStarting HTTPS server...")
    print("Note: Using adhoc SSL certificates (self-signed)")
    print("\nEndpoint: https://0.0.0.0:8443/upload")
    print("Method: POST")
    print("Content-Type: image/jpeg")
    print("="*60)
    print("\nPress Ctrl+C to stop the server\n")

    # Run with HTTPS (self-signed certificate)
    # For production, use proper certificates
    app.run(
        host='0.0.0.0',
        port=8443,
        ssl_context='adhoc',
        debug=True
    )
