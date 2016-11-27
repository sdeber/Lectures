
(defun parse-literal (string)
  (loop
     for c across string
     until (char= c #\newline)
     when (char/= c #\space #\( #\))
     collect c))


(defun parse-clause (string)
  (let ((predicate-symbol nil)
	(sign 1)
	(ground-terms nil)
	(nonground-terms nil))
    (loop with status = :predicate
       for c across string
       do  (if (eql status :predicate)
	       (if (char= #\~ c)
		   (setf sign -1)
		   (setf predicate-symbol (* (char-int c) sign) status :opening))
	       (cond ((and (char= c #\() (eql status :opening))
		      (setf status :variable))
		     ((and (char= c #\space) (eql status :opening))
		      (setf status :ground))
		     ((and (char= c #\)) (eql status :variable-closing))
		      (setf status :predicate))
		     ((and (char= c #\space) (eql status :ground-closing))
		      (setf status :predicate))
		     ;;ground terms
		     ((and (alpha-char-p c) (char< c #\v) (eql status :variable)) 
		      (push (list predicate-symbol c) ground-terms)
		      (setf status :variable-closing))
		     ;;predicate with variables
		     ((and (alpha-char-p c) (char>= c #\v) (eql status :variable))
		      (let ((term (assoc c nonground-terms)))
			(if (null term)
			    (setf nonground-terms (acons c (list (list predicate-symbol (gensym))) nonground-terms))
			    (push (list predicate-symbol (cadadr term)) (cdr term))))
		      (setf status :variable-closing))
		     ((char= c #\space) nil)
		     (t (error "syntax-error")))))
    (if (null ground-terms)
	(loop for x in nonground-terms
	   collect (cdr x))
	(cons ground-terms (loop for x in nonground-terms
			      collect (cdr x))))))

(defun parse-p (file-name)
  (let ((stream (open file-name)))
    (do ((clause (read-line stream nil nil)
		 (read-line stream nil nil))
	 (formula nil))
	((null clause) (close stream) formula)
      (push (parse-clause clause) formula))))