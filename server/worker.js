// Cloudflare Worker example. Configure OPENAI_API_KEY as a Worker secret.
export default {
  async fetch(request, env) {
    if (request.method !== "POST") return new Response("Use POST", { status: 405 });
    if (!request.headers.get("Content-Type")?.includes("application/json")) {
      return new Response("Expected application/json", { status: 415 });
    }
    let body;
    try { body = await request.json(); }
    catch { return new Response("Invalid JSON", { status: 400 }); }
    const question = String(body.question || "").trim().slice(0, 1200);
    if (!question) return new Response("Please enter a question.", { status: 400 });
    if (!env.OPENAI_API_KEY) return new Response("AI service is not configured.", { status: 503 });

    const upstream = await fetch("https://api.openai.com/v1/responses", {
      method: "POST",
      headers: {
        "Authorization": "Bearer " + env.OPENAI_API_KEY,
        "Content-Type": "application/json"
      },
      body: JSON.stringify({
        model: env.MODEL || "gpt-4.1-mini",
        instructions: "You are GD AI, an assistant for Geometry Dash. Answer only what you can support. Prefer official Geometry Dash and Geode documentation for technical facts. Clearly distinguish confirmed facts from community conventions. If uncertain or information may have changed, say so and do not guess. Never claim 100% certainty. Keep answers concise and practical.",
        input: question,
        max_output_tokens: 500
      })
    });
    const data = await upstream.json();
    if (!upstream.ok) return new Response("AI provider error (" + upstream.status + ").", { status: 502 });
    return new Response(data.output_text || "I couldn't produce an answer. Please try again.", {
      headers: { "Content-Type": "text/plain; charset=utf-8", "Cache-Control": "no-store" }
    });
  }
};
