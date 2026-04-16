#include "word_rnn.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

static float* vector(int n) {
    return (float*)calloc(n, sizeof(float));
}

static float** matrix(int rows, int cols) {
    float** m = (float**)malloc(rows * sizeof(float*));
    for (int i = 0; i < rows; i++)
        m[i] = (float*)calloc(cols, sizeof(float));
    return m;
}

static void free_matrix(float** m, int rows) {
    if (!m) return;
    for (int i = 0; i < rows; i++) free(m[i]);
    free(m);
}

static void random_init_matrix(float** m, int rows, int cols, float scale) {
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            m[i][j] = ((float)rand() / RAND_MAX - 0.5f) * scale;
}

static void random_init_vector(float* v, int n, float scale) {
    for (int i = 0; i < n; i++)
        v[i] = ((float)rand() / RAND_MAX - 0.5f) * scale;
}

static void matmul(float** A, float* x, float* y, int rows, int cols) {
    for (int i = 0; i < rows; i++) {
        y[i] = 0.0f;
        for (int j = 0; j < cols; j++)
            y[i] += A[i][j] * x[j];
    }
}

static void matmul_T(float** A, float* x, float* y, int rows, int cols) {
    for (int j = 0; j < cols; j++) {
        y[j] = 0.0f;
        for (int i = 0; i < rows; i++)
            y[j] += A[i][j] * x[i];
    }
}

static void vec_add(float* a, float* b, int n) {
    for (int i = 0; i < n; i++) a[i] += b[i];
}

static void tanh_vec(float* v, int n) {
    for (int i = 0; i < n; i++) v[i] = tanhf(v[i]);
}

static void softmax(float* v, int n) {
    float max = v[0];
    for (int i = 1; i < n; i++) if (v[i] > max) max = v[i];
    float sum = 0.0f;
    for (int i = 0; i < n; i++) {
        v[i] = expf(v[i] - max);
        sum += v[i];
    }
    for (int i = 0; i < n; i++) v[i] /= sum;
}

static float cross_entropy_loss(float* probs, int target) {
    return -logf(probs[target] + 1e-8f);
}

WordRNN* word_rnn_create(int vocab_size, int hidden_size) {
    WordRNN* m = (WordRNN*)malloc(sizeof(WordRNN));
    m->vocab_size = vocab_size;
    m->hidden_size = hidden_size;
    float scale = 0.01f;

    m->Wxh = matrix(hidden_size, vocab_size);
    m->Whh = matrix(hidden_size, hidden_size);
    m->Why = matrix(vocab_size, hidden_size);
    m->bh  = vector(hidden_size);
    m->by  = vector(vocab_size);

    random_init_matrix(m->Wxh, hidden_size, vocab_size, scale);
    random_init_matrix(m->Whh, hidden_size, hidden_size, scale);
    random_init_matrix(m->Why, vocab_size, hidden_size, scale);

    m->dWxh = matrix(hidden_size, vocab_size);
    m->dWhh = matrix(hidden_size, hidden_size);
    m->dWhy = matrix(vocab_size, hidden_size);
    m->dbh  = vector(hidden_size);
    m->dby  = vector(vocab_size);

    m->h_states = NULL;
    m->x_states = NULL;
    m->y_targets = NULL;
    return m;
}

void word_rnn_free(WordRNN* m) {
    if (!m) return;
    free_matrix(m->Wxh, m->hidden_size);
    free_matrix(m->Whh, m->hidden_size);
    free_matrix(m->Why, m->vocab_size);
    free(m->bh); free(m->by);
    free_matrix(m->dWxh, m->hidden_size);
    free_matrix(m->dWhh, m->hidden_size);
    free_matrix(m->dWhy, m->vocab_size);
    free(m->dbh); free(m->dby);
    if (m->h_states) free_matrix(m->h_states, m->hidden_size);
    if (m->x_states) free_matrix(m->x_states, m->hidden_size);
    free(m->y_targets);
    free(m);
}

static float forward_sequence(WordRNN* m, int* inputs, int* targets, int length,
                              float* h_prev, float* loss_out) {
    float loss = 0.0f;
    float* h = vector(m->hidden_size);
    float* h_new = vector(m->hidden_size);
    float* y = vector(m->vocab_size);
    memcpy(h, h_prev, m->hidden_size * sizeof(float));

    for (int t = 0; t < length; t++) {
        memcpy(m->h_states[t], h, m->hidden_size * sizeof(float));
        memset(m->x_states[t], 0, m->vocab_size * sizeof(float));
        m->x_states[t][inputs[t]] = 1.0f;
        m->y_targets[t] = targets[t];

        float* Wxh_x = vector(m->hidden_size);
        float* Whh_h = vector(m->hidden_size);
        matmul(m->Wxh, m->x_states[t], Wxh_x, m->hidden_size, m->vocab_size);
        matmul(m->Whh, h, Whh_h, m->hidden_size, m->hidden_size);
        for (int i = 0; i < m->hidden_size; i++)
            h_new[i] = Wxh_x[i] + Whh_h[i] + m->bh[i];
        tanh_vec(h_new, m->hidden_size);
        matmul(m->Why, h_new, y, m->vocab_size, m->hidden_size);
        vec_add(y, m->by, m->vocab_size);
        softmax(y, m->vocab_size);
        loss += cross_entropy_loss(y, targets[t]);
        memcpy(h, h_new, m->hidden_size * sizeof(float));
        free(Wxh_x); free(Whh_h);
    }
    memcpy(h_prev, h, m->hidden_size * sizeof(float));
    *loss_out = loss / length;
    free(h); free(h_new); free(y);
    return loss;
}

static void backward_sequence(WordRNN* m, int length, float* h_prev) {
    for (int i = 0; i < m->hidden_size; i++) {
        memset(m->dWxh[i], 0, m->vocab_size * sizeof(float));
        memset(m->dWhh[i], 0, m->hidden_size * sizeof(float));
    }
    for (int i = 0; i < m->vocab_size; i++)
        memset(m->dWhy[i], 0, m->hidden_size * sizeof(float));
    memset(m->dbh, 0, m->hidden_size * sizeof(float));
    memset(m->dby, 0, m->vocab_size * sizeof(float));

    float* dh_next = vector(m->hidden_size);
    float* dh = vector(m->hidden_size);
    float* dy = vector(m->vocab_size);
    memset(dh_next, 0, m->hidden_size * sizeof(float));

    for (int t = length-1; t >= 0; t--) {
        float* h_curr = m->h_states[t];
        float* y = vector(m->vocab_size);
        matmul(m->Why, h_curr, y, m->vocab_size, m->hidden_size);
        vec_add(y, m->by, m->vocab_size);
        softmax(y, m->vocab_size);
        for (int i = 0; i < m->vocab_size; i++) dy[i] = y[i];
        dy[m->y_targets[t]] -= 1.0f;
        for (int i = 0; i < m->vocab_size; i++) {
            for (int j = 0; j < m->hidden_size; j++)
                m->dWhy[i][j] += dy[i] * h_curr[j];
            m->dby[i] += dy[i];
        }
        matmul_T(m->Why, dy, dh, m->vocab_size, m->hidden_size);
        for (int i = 0; i < m->hidden_size; i++) dh[i] += dh_next[i];
        for (int i = 0; i < m->hidden_size; i++)
            dh[i] *= (1.0f - h_curr[i] * h_curr[i]);
        for (int i = 0; i < m->hidden_size; i++) m->dbh[i] += dh[i];
        for (int i = 0; i < m->hidden_size; i++) {
            for (int j = 0; j < m->vocab_size; j++)
                m->dWxh[i][j] += dh[i] * m->x_states[t][j];
            float* h_prev_t = (t > 0) ? m->h_states[t-1] : h_prev;
            for (int j = 0; j < m->hidden_size; j++)
                m->dWhh[i][j] += dh[i] * h_prev_t[j];
        }
        matmul_T(m->Whh, dh, dh_next, m->hidden_size, m->hidden_size);
        free(y);
    }
    free(dh_next); free(dh); free(dy);
}

static void update_weights(WordRNN* m, float lr) {
    for (int i = 0; i < m->hidden_size; i++) {
        for (int j = 0; j < m->vocab_size; j++)
            m->Wxh[i][j] -= lr * m->dWxh[i][j];
        for (int j = 0; j < m->hidden_size; j++)
            m->Whh[i][j] -= lr * m->dWhh[i][j];
        m->bh[i] -= lr * m->dbh[i];
    }
    for (int i = 0; i < m->vocab_size; i++) {
        for (int j = 0; j < m->hidden_size; j++)
            m->Why[i][j] -= lr * m->dWhy[i][j];
        m->by[i] -= lr * m->dby[i];
    }
}

static void clip_gradients(WordRNN* m, float threshold) {
    float norm = 0.0f;
    for (int i = 0; i < m->hidden_size; i++)
        for (int j = 0; j < m->vocab_size; j++) norm += m->dWxh[i][j] * m->dWxh[i][j];
    for (int i = 0; i < m->hidden_size; i++)
        for (int j = 0; j < m->hidden_size; j++) norm += m->dWhh[i][j] * m->dWhh[i][j];
    for (int i = 0; i < m->vocab_size; i++)
        for (int j = 0; j < m->hidden_size; j++) norm += m->dWhy[i][j] * m->dWhy[i][j];
    for (int i = 0; i < m->hidden_size; i++) norm += m->dbh[i] * m->dbh[i];
    for (int i = 0; i < m->vocab_size; i++) norm += m->dby[i] * m->dby[i];
    norm = sqrtf(norm);
    if (norm > threshold) {
        float scale = threshold / norm;
        for (int i = 0; i < m->hidden_size; i++)
            for (int j = 0; j < m->vocab_size; j++) m->dWxh[i][j] *= scale;
        for (int i = 0; i < m->hidden_size; i++)
            for (int j = 0; j < m->hidden_size; j++) m->dWhh[i][j] *= scale;
        for (int i = 0; i < m->vocab_size; i++)
            for (int j = 0; j < m->hidden_size; j++) m->dWhy[i][j] *= scale;
        for (int i = 0; i < m->hidden_size; i++) m->dbh[i] *= scale;
        for (int i = 0; i < m->vocab_size; i++) m->dby[i] *= scale;
    }
}

void word_rnn_train(WordRNN* m, int* data, int data_len, int epochs,
                    int seq_length, float lr, int verbose) {
    if (m->h_states) free_matrix(m->h_states, seq_length);
    if (m->x_states) free_matrix(m->x_states, seq_length);
    if (m->y_targets) free(m->y_targets);
    m->h_states = matrix(seq_length, m->hidden_size);
    m->x_states = matrix(seq_length, m->vocab_size);
    m->y_targets = (int*)malloc(seq_length * sizeof(int));

    float* h = vector(m->hidden_size);
    for (int epoch = 0; epoch < epochs; epoch++) {
        memset(h, 0, m->hidden_size * sizeof(float));
        float epoch_loss = 0.0f;
        int num_batches = 0;
        int p = 0;
        while (p + seq_length + 1 < data_len) {
            int inputs[seq_length];
            int targets[seq_length];
            for (int i = 0; i < seq_length; i++) {
                inputs[i] = data[p + i];
                targets[i] = data[p + i + 1];
            }
            float loss;
            forward_sequence(m, inputs, targets, seq_length, h, &loss);
            epoch_loss += loss;
            num_batches++;
            backward_sequence(m, seq_length, h);
            clip_gradients(m, 5.0f);
            update_weights(m, lr);
            p += seq_length;
        }
        if (verbose) {
            printf("Época %d/%d, Pérdida: %.4f\n", epoch+1, epochs, epoch_loss / num_batches);
        }
    }
    free(h);
    free_matrix(m->h_states, seq_length);
    free_matrix(m->x_states, seq_length);
    free(m->y_targets);
    m->h_states = NULL;
    m->x_states = NULL;
    m->y_targets = NULL;
}

void word_rnn_generate(WordRNN* m, Vocabulary* vocab, int num_words,char array[num_words][WORD_LENGTH], const char* seed_word) {
    float* h = vector(m->hidden_size);
    memset(h, 0, m->hidden_size * sizeof(float));
    int idx = vocab_lookup(vocab, seed_word);
    if (idx < 0) {
        printf("[Semilla no encontrada, usando palabra aleatoria]\n");
        idx = rand() % m->vocab_size;
    }
    float* x = vector(m->vocab_size);
    float* h_new = vector(m->hidden_size);
    float* y = vector(m->vocab_size);

    for (int step = 0; step < num_words ; step++) {
        memset(x, 0, m->vocab_size * sizeof(float));
        x[idx] = 1.0f;
        float* Wxh_x = vector(m->hidden_size);
        float* Whh_h = vector(m->hidden_size);
        matmul(m->Wxh, x, Wxh_x, m->hidden_size, m->vocab_size);
        matmul(m->Whh, h, Whh_h, m->hidden_size, m->hidden_size);
        for (int i = 0; i < m->hidden_size; i++)
            h_new[i] = Wxh_x[i] + Whh_h[i] + m->bh[i];
        tanh_vec(h_new, m->hidden_size);
        matmul(m->Why, h_new, y, m->vocab_size, m->hidden_size);
        vec_add(y, m->by, m->vocab_size);
        softmax(y, m->vocab_size);

        float r = (float)rand() / RAND_MAX;
        float cum = 0.0f;
        for (idx = 0; idx < m->vocab_size; idx++) {
            cum += y[idx];
            if (r <= cum) break;
        }
        size_t len=strlen(vocab->idx2word[idx]);
        strncpy(array[step],vocab->idx2word[idx],len);
        array[step][len]='\0';
        memcpy(h, h_new, m->hidden_size * sizeof(float));
        free(Wxh_x); free(Whh_h);
    }
    printf("\n");
    free(h); free(x); free(h_new); free(y);
}

void word_rnn_save_weights(const WordRNN* m, const char* filename) {
    FILE* f = fopen(filename, "wb");
    if (!f) return;
    fwrite(&m->vocab_size, sizeof(int), 1, f);
    fwrite(&m->hidden_size, sizeof(int), 1, f);
    for (int i = 0; i < m->hidden_size; i++)
        fwrite(m->Wxh[i], sizeof(float), m->vocab_size, f);
    for (int i = 0; i < m->hidden_size; i++)
        fwrite(m->Whh[i], sizeof(float), m->hidden_size, f);
    for (int i = 0; i < m->vocab_size; i++)
        fwrite(m->Why[i], sizeof(float), m->hidden_size, f);
    fwrite(m->bh, sizeof(float), m->hidden_size, f);
    fwrite(m->by, sizeof(float), m->vocab_size, f);
    fclose(f);
}

WordRNN* word_rnn_load_weights(const char* filename) {
    FILE* f = fopen(filename, "rb");
    if (!f) return NULL;
    int vocab_size, hidden_size;
    fread(&vocab_size, sizeof(int), 1, f);
    fread(&hidden_size, sizeof(int), 1, f);
    WordRNN* m = word_rnn_create(vocab_size, hidden_size);
    for (int i = 0; i < hidden_size; i++)
        fread(m->Wxh[i], sizeof(float), vocab_size, f);
    for (int i = 0; i < hidden_size; i++)
        fread(m->Whh[i], sizeof(float), hidden_size, f);
    for (int i = 0; i < vocab_size; i++)
        fread(m->Why[i], sizeof(float), hidden_size, f);
    fread(m->bh, sizeof(float), hidden_size, f);
    fread(m->by, sizeof(float), vocab_size, f);
    fclose(f);
    return m;
}
