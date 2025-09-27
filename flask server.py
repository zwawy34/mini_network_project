from flask import Flask, request, render_template_string

app = Flask(__name__)

bin_status = "No data received yet"

@app.route('/bin', methods=['POST'])
def receive_data():
    global bin_status
    if request.method == 'POST':
        status = request.form.get('status')
        
        if status == '1':
            bin_status = "Full"
        else:
            bin_status = "Empty"

        print("===== Received data =====")
        print(f"Bin Status: {bin_status}")
        
        return "Data received successfully", 200
    else:
        return "Method not allowed", 405

@app.route('/')
def display_data():
    html_code = """
    <!DOCTYPE html>
    <html>
    <head>
        <title>Smart Bin Status</title>
        <meta http-equiv="refresh" content="5">
    </head>
    <body>
        <h1>Smart Bin Status</h1>
        <p>Current Bin Status: <b>{{ status }}</b></p>
    </body>
    </html>
    """
    return render_template_string(html_code, status=bin_status)

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000)